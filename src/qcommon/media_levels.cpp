// The level count by which the caches of sounds, images and models know what the current
// level uses, and the purge of those caches at the start and end of a level load. The
// release kept it in the renderer; it is the engine's, and each renderer is told through
// refexport_t (docs/decisions/0027-renderer-boundary.md). The bodies are the release's
// RE_RegisterMedia_* in tr_model.cpp, with the renderer's part moved into the renderer.

#include "../server/exe_headers.h"

#include "models.h"

extern qboolean SND_RegisterAudio_LevelLoadEnd(qboolean bDeleteEverythingNotUsedThisLevel);
extern qboolean gbAlreadyDoingLoad;

static int giRegisterMedia_CurrentLevel=0;
static qboolean gbAllowScreenDissolve = qtrue;
//
// param "bAllowScreenDissolve" is just a convenient way of getting hold of a bool which can be checked by the code that
//	issues the InitDissolve command later in Com_RegisterMedia_LevelLoadEnd()
//
void Com_RegisterMedia_LevelLoadBegin(const char *psMapName, ForceReload_e eForceReload, qboolean bAllowScreenDissolve)
{
	gbAllowScreenDissolve = bAllowScreenDissolve;

	// for development purposes we may want to ditch certain media just before loading a map...
	//
	if (eForceReload == eForceReload_BSP || eForceReload == eForceReload_ALL)
	{
		CM_DeleteCachedMap(qtrue);
	}
	re.RegisterMedia_LevelLoadBegin(eForceReload);
	if (eForceReload == eForceReload_MODELS || eForceReload == eForceReload_ALL)
	{
		RE_RegisterModels_DeleteAll();
	}

	// at some stage I'll probably want to put some special logic here, like not incrementing the level number
	//	when going into a map like "brig" or something, so returning to the previous level doesn't require an
	//	asset reload etc, but for now...
	//
	// only bump level number if we're not on the same level.
	//	Note that this will hide uncached models, which is perhaps a bad thing?...
	//
	static char sPrevMapName[MAX_QPATH]={0};
	if (Q_stricmp( psMapName,sPrevMapName ))
	{
		Q_strncpyz( sPrevMapName, psMapName, sizeof(sPrevMapName) );
		giRegisterMedia_CurrentLevel++;
	}
}

int Com_RegisterMedia_GetLevel(void)
{
	return giRegisterMedia_CurrentLevel;
}

void Com_RegisterMedia_LevelLoadEnd(void)
{
	RE_RegisterModels_LevelLoadEnd(qfalse);
	re.RegisterMedia_LevelLoadEnd();
	SND_RegisterAudio_LevelLoadEnd(qfalse);

	if (gbAllowScreenDissolve)
	{
		re.InitDissolve(qfalse);
	}

	S_RestartMusic();

	gbAlreadyDoingLoad = qfalse;
}
