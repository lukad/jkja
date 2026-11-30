// The model table: the handles of models of every kind, in one space, with the data of
// Ghoul2 models that game logic needs whatever renderer runs, or none. A renderer keeps
// what it draws of a model under the same handle (docs/decisions/0027-renderer-boundary.md).

#ifndef QCOMMON_MODELS_H
#define QCOMMON_MODELS_H

#include "../game/q_shared.h"
#include "mdx_format.h"

typedef enum {
	MOD_BAD,
	MOD_BRUSH,
	MOD_MESH,
/*
Ghoul2 Insert Start
*/
   	MOD_MDXM,
	MOD_MDXA
/*
Ghoul2 Insert End
*/

} modtype_t;

typedef struct model_s {
	char		name[MAX_QPATH];
	modtype_t	type;
	int			index;				// model = R_GetModelByHandle( model->index )
	
	int			dataSize;			// just for listing purposes
/*
Ghoul2 Insert Start
*/
	mdxmHeader_t *mdxm;				// only if type == MOD_GL2M which is a GHOUL II Mesh file NOT a GHOUL II animation file
	mdxaHeader_t *mdxa;				// only if type == MOD_GL2A which is a GHOUL II Animation file
/*
Ghoul2 Insert End
*/
	unsigned char	numLods;
} model_t;


#define	MAX_MOD_KNOWN	1024

model_t		*R_GetModelByHandle( qhandle_t hModel );
qhandle_t	RE_RegisterModel( const char *name );

// The loaders of Ghoul2 files (ghoul2/G2_models.cpp).
qboolean	R_LoadMDXM (model_t *mod, void *buffer, const char *name, qboolean &bAlreadyCached );
qboolean	R_LoadMDXA (model_t *mod, void *buffer, const char *name, qboolean &bAlreadyCached );

// The model file cache (models.cpp). The engine sets it up and empties it.
void		RE_RegisterModels_Init(void);
void		RE_RegisterModels_DeleteAll(void);
// Frees cached models that the current level does not use, or, without the argument,
// those of earlier levels while the cache is over r_modelpoolmegs. Returns qtrue if
// anything was freed.
qboolean	RE_RegisterModels_LevelLoadEnd(qboolean bDeleteEverythingNotUsedThisLevel = qfalse );
void		RE_RegisterModels_Info_f(void);

// For the loaders of model files. GetDiskFile returns the cached data of a file, or reads
// it from disk; Malloc keeps the data of a file just read in the cache, or returns the
// cached data and sets *pqbAlreadyFound.
qboolean	RE_RegisterModels_GetDiskFile(const char *psModelFileName, void **ppvBuffer, qboolean *pqbAlreadyCached);
void*		RE_RegisterModels_Malloc(int iSize, void *pvDiskBufferIfJustLoaded, const char *psModelFileName, qboolean *pqbAlreadyFound, memtag_t eTag);
// The surfaces of a Ghoul2 mesh whose shaders the renderer looked up at the first load.
void		RE_RegisterModels_StoreGhoul2ShaderSurface(const char *psModelFileName, int iSurface);
int			RE_RegisterModels_GetGhoul2ShaderSurfaces(const char *psModelFileName, const int **ppiSurfaces);

// The texts of animation.cfg files, read once (models.cpp).
int			RE_GetAnimationCFG(const char *psCFGFilename, char *psDest, int iDestSize);
void		RE_AnimationCFGs_DeleteAll(void);

#endif
