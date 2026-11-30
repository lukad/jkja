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

// The model file cache (models.cpp). The engine sets it up and empties it.
void		RE_RegisterModels_Init(void);
void		RE_RegisterModels_DeleteAll(void);
// Frees cached models that the current level does not use, or, without the argument,
// those of earlier levels while the cache is over r_modelpoolmegs. Returns qtrue if
// anything was freed.
qboolean	RE_RegisterModels_LevelLoadEnd(qboolean bDeleteEverythingNotUsedThisLevel = qfalse );

#endif
