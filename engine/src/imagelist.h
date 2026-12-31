/********************************************************************/

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

/*    Copyright 2000 MetaCard Corporation.  All Rights Reserved.    */
/*    The software contained in this listing is proprietary to      */
/*    MetaCard Corporation, Boulder, Colorado and is covered by     */
/*    U.S. and other copyright protection.  Unauthorized copying    */
/*    adaptation, distribution, use or display is prohibited  and   */
/*    may be subject to civil and criminal penalties.  disclosure   */
/*    to others is prohibited.                                      */
/********************************************************************/
//
// List of patterns
//
#ifndef	IMAGELIST_H
#define	IMAGELIST_H

#include "dllst.h"
#include "graphics.h"

////////////////////////////////////////////////////////////////////////////////

struct OXTPattern;
// IM-2014-05-13: [[ HiResPatterns ]] Make OXTPattern struct opaque:
// access to image and transform now through accessor functions
typedef OXTPattern *OXTPatternRef;

class OXTImage;
class OXTImageRep;

////////// (pattern.cpp)

// IM-2014-05-13: [[ HiResPatterns ]] Create pattern from bitmap image at given scale
// IM-2014-05-21: [[ HiResPatterns ]] Add filter param to pattern creation functions
extern bool OXTPatternCreate(const OXTGRaster &p_raster, OXTGFloat p_scale, OXTGImageFilter p_filter, OXTPatternRef &r_pattern);

// IM-2014-05-13: [[ HiResPatterns ]] Create pattern from source rep and transform
// IM-2014-05-21: [[ HiResPatterns ]] Add filter param to pattern creation functions
extern bool OXTPatternCreate(OXTImageRep *p_source, OXTGAffineTransform p_transform, OXTGImageFilter p_filter, OXTPatternRef &r_pattern);

extern OXTPatternRef OXTPatternRetain(OXTPatternRef p_pattern);
extern void OXTPatternRelease(OXTPatternRef p_pattern);

extern bool OXTPatternIsOpaque(OXTPatternRef p_pattern);

extern OXTImageRep *OXTPatternGetSource(OXTPatternRef p_pattern);

extern OXTGAffineTransform OXTPatternGetTransform(OXTPatternRef p_pattern);

// IM-2014-05-13: [[ HiResPatterns ]] Return the logical width + height of the pattern (after transform is applied)
extern bool OXTPatternGetGeometry(OXTPatternRef p_pattern, uint32_t &r_width, uint32_t &r_height);

// IM-2014-05-21: [[ HiResPatterns ]] Get the image filter to use with this pattern
extern bool OXTPatternGetFilter(OXTPatternRef p_pattern, OXTGImageFilter &r_filter);

// IM-2014-05-13: [[ HiResPatterns ]] Obtain an image & transform most suitable for the current transform of the target context
extern bool OXTPatternLockForContextTransform(OXTPatternRef p_pattern, const OXTGAffineTransform &p_transform, OXTGImageRef &r_image, OXTGAffineTransform &r_pattern_transform);
// IM-2014-05-13: [[ HiResPatterns ]] Release the image returned by OXTPatternLock...
extern void OXTPatternUnlock(OXTPatternRef p_pattern, OXTGImageRef p_locked_image);

////////////////////////////////////////////////////////////////////////////////

class OXTImageListNode : public OXTDLlist
{
	OXTImage *source;
	OXTPatternRef image;
	uint32_t refcount;

public:
	OXTImageListNode(OXTImage *isource);
	~OXTImageListNode();
	
	// MW-2009-02-02: [[ Improved image search ]]
	// Previously, the OXTPixmapnodes were keyed on image id, however they are now
	// keyed on OXTImage*'s since ids are not necessarily unique.
	bool allocimage(OXTImage* source, OXTPatternRef &r_image);
	bool freeimage(OXTPatternRef image);
	bool unreferenced();
	
	OXTImageListNode *next()
	{
		return (OXTImageListNode *)OXTDLlist::next();
	}
	OXTImageListNode *prev()
	{
		return (OXTImageListNode *)OXTDLlist::prev();
	}
	void totop(OXTImageListNode *&list)
	{
		OXTDLlist::totop((OXTDLlist *&)list);
	}
	void insertto(OXTImageListNode *&list)
	{
		OXTDLlist::insertto((OXTDLlist *&)list);
	}
	void appendto(OXTImageListNode *&list)
	{
		OXTDLlist::appendto((OXTDLlist *&)list);
	}
	void append(OXTImageListNode *node)
	{
		OXTDLlist::append((OXTDLlist *)node);
	}
	void splitat(OXTImageListNode *node)
	{
		OXTDLlist::splitat((OXTDLlist *)node) ;
	}
	OXTImageListNode *remove(OXTImageListNode *&list)
	{
		return (OXTImageListNode *)OXTDLlist::remove((OXTDLlist *&)list);
	}
};

class OXTImageList
{
	OXTImageListNode *images;
public:
	OXTImageList();
	~OXTImageList();
	OXTPatternRef allocpat(uint4 id, OXTObject *optr);
	void freepat(OXTPatternRef &pat);
};

// What the images that are used for patterns look like, in one list for all of the engine,
// so that each image is there once. OXTPatternAllocate finds the image from an object, and
// is nil when there is none; OXTPatternFree clears what it is given
OXTPatternRef OXTPatternAllocate(uint4 p_image_id, OXTObject *p_object);
void OXTPatternFree(OXTPatternRef& x_pattern);

// As the engine starts and ends
void OXTPatternsClear(void);
void OXTPatternsInitialize(void);
void OXTPatternsFinalize(void);
#endif
