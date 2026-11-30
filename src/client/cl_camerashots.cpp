// The screenshot harness: pictures of the world from the cameras of a list, with the
// game clock stopped (docs/decisions/0028-screenshot-harness.md).
//
//   camerashots <list>
//
// is given before or after the map is loaded. Each line of the list other than blank
// lines and # comments is
//
//   name x y z pitch yaw roll fov
//
// The command sets fixedtime, so that every frame advances the game by the same time,
// waits until the level is entered, lets the game run warmUpFrames frames, and stops the
// game clock as the menus do. Then, for each camera, the client replaces the view of the
// 3D scenes the game hands to the renderer, draws nothing in 2D, and after settleFrames
// frames has the renderer write the frame to
// camerashots/<renderer>/<map>/<name>.tga under the home path. After the last camera
// it quits.
//
// The server still sends the entities that the player, not the camera, can see.

#include "client.h"

#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct Camera {
	std::string name;
	vec3_t origin;
	vec3_t angles;
	float fov;
};

enum class Phase { off, waitingForLevel, warmingUp, shooting };

// The length of a frame while the harness runs, in milliseconds.
constexpr int frameMsec = 16;

// The frames the game runs before its clock is stopped: entities that move at the start
// of a level have moved, the same way in every run.
constexpr int warmUpFrames = 100;

// The frames drawn from each camera before its picture is taken, for whatever a renderer
// settles over frames.
constexpr int settleFrames = 4;

Phase phase = Phase::off;
std::vector<Camera> cameras;
std::size_t current;
int frames;
std::string directory;

bool ReadList(const char *path, std::vector<Camera> &list) {
	std::ifstream file(path);
	if (!file) {
		Com_Printf("camerashots: cannot read %s\n", path);
		return false;
	}

	std::string line;
	for (int number = 1; std::getline(file, line); ++number) {
		const std::size_t start = line.find_first_not_of(" \t\r");
		if (start == std::string::npos || line[start] == '#') {
			continue;
		}

		std::istringstream fields(line);
		Camera camera;
		std::string rest;
		if (!(fields >> camera.name >> camera.origin[0] >> camera.origin[1] >> camera.origin[2] >>
		      camera.angles[PITCH] >> camera.angles[YAW] >> camera.angles[ROLL] >> camera.fov) ||
		    (fields >> rest) || camera.fov <= 0.0f || camera.fov >= 180.0f) {
			Com_Printf("camerashots: %s:%d is not \"name x y z pitch yaw roll fov\"\n", path,
			           number);
			return false;
		}
		for (const Camera &other : list) {
			if (other.name == camera.name) {
				Com_Printf("camerashots: %s:%d: %s is there twice\n", path, number,
				           camera.name.c_str());
				return false;
			}
		}
		list.push_back(camera);
	}

	if (list.empty()) {
		Com_Printf("camerashots: %s lists no camera\n", path);
		return false;
	}
	return true;
}

// fixedtime is a cheat, and the client puts it back to 0 when the game state of a level
// arrives with cheats off. It is set again in every frame of the client, before the next
// frame of the engine reads it.
void KeepFrameTime() {
	if (Cvar_VariableIntegerValue("fixedtime") != frameMsec) {
		Cvar_SetValue("fixedtime", frameMsec);
	}
}

void CameraShots_f(void) {
	if (Cmd_Argc() != 2) {
		Com_Printf("usage: camerashots <list>\n");
		return;
	}

	std::vector<Camera> list;
	if (!ReadList(Cmd_Argv(1), list)) {
		return;
	}

	cameras = std::move(list);
	KeepFrameTime();
	phase = Phase::waitingForLevel;
	Com_Printf("camerashots: %d cameras from %s\n", static_cast<int>(cameras.size()), Cmd_Argv(1));
}

// Where the pictures of this run go: the renderer's name and the map's.
std::string Directory() {
	const char *renderer = Cvar_VariableString("r_renderer");
	const char *map = Cvar_VariableString("mapname");
	return std::string("camerashots/") + (renderer[0] ? renderer : "legacy") + "/" +
	       (map[0] ? map : "unknown");
}

} // namespace

void CL_CameraShots_Init(void) {
	Cmd_AddCommand("camerashots", CameraShots_f);
}

void CL_CameraShots_Frame(void) {
	if (phase == Phase::off) {
		return;
	}
	KeepFrameTime();

	switch (phase) {
	case Phase::off:
		return;

	case Phase::waitingForLevel:
		if (cls.state == CA_ACTIVE) {
			phase = Phase::warmingUp;
			frames = 0;
		}
		return;

	case Phase::warmingUp:
		if (++frames < warmUpFrames) {
			return;
		}
		Cvar_Set("cl_paused", "1");
		directory = Directory();
		phase = Phase::shooting;
		current = 0;
		frames = 0;
		break;

	case Phase::shooting:
		break;
	}

	// The picture of the current camera was taken at the end of the last frame.
	if (frames == settleFrames) {
		frames = 0;
		if (++current == cameras.size()) {
			phase = Phase::off;
			Com_Printf("camerashots: %d pictures in %s\n", static_cast<int>(cameras.size()),
			           directory.c_str());
			Cbuf_AddText("quit\n");
			return;
		}
	}

	if (++frames == settleFrames && re.CaptureNextFrame) {
		re.CaptureNextFrame(va("%s/%s.tga", directory.c_str(), cameras[current].name.c_str()));
	}
}

bool CL_CameraShots_Active(void) {
	return phase == Phase::shooting;
}

const refdef_t *CL_CameraShots_Scene(const refdef_t *scene, refdef_t &replaced) {
	if (phase != Phase::shooting) {
		return scene;
	}
	if (scene->rdflags & RDF_NOWORLDMODEL) {
		return nullptr;
	}

	const Camera &camera = cameras[current];
	replaced = *scene;
	AnglesToAxis(camera.angles, replaced.viewaxis);

	// The sky of a portal sky is drawn from the portal's position, looking the way the
	// camera looks.
	if (!(scene->rdflags & RDF_SKYBOXPORTAL)) {
		VectorCopy(camera.origin, replaced.vieworg);
		replaced.viewContents = CM_PointContents(camera.origin, 0);
		memset(replaced.areamask, 0, sizeof(replaced.areamask));
		CM_WriteAreaBits(replaced.areamask, CM_LeafArea(CM_PointLeafnum(camera.origin)));
	}

	replaced.x = 0;
	replaced.y = 0;
	replaced.width = cls.glconfig.vidWidth;
	replaced.height = cls.glconfig.vidHeight;
	replaced.fov_x = camera.fov;
	const double halfX = camera.fov * M_PI / 360.0;
	replaced.fov_y = static_cast<float>(
	    std::atan(std::tan(halfX) * replaced.height / replaced.width) * 360.0 / M_PI);
	return &replaced;
}
