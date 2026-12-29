/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "parsedef.h"
#include "objdefs.h"

#include "dispatch.h"
#include "stack.h"
#include "image.h"
#include "imagelist.h"
#include "object-host.h"

#include "graphics_util.h"

////////////////////////////////////////////////////////////////////////////////

// MW-2009-02-02: [[ Improved image search ]]
// The pixmap list provides a reference counted wrapper around Pixmaps that have been
// derived from resolved images. In order to provide the improved image search, we
// need to key on the actual image object rather than the id, since we may have patterns
// set to the same id which resolve to different image objects.

// At some point we could replace this entire thing with a reference counted Pattern
// object and use a cache to do the mapping.

MCImageListNode::MCImageListNode(MCImage *p_source)
{
	source = p_source;
	image = nil;
	refcount = 0;
}

MCImageListNode::~MCImageListNode()
{
	MCPatternRelease(image);
}

bool MCImageListNode::allocimage(MCImage* p_source, MCPatternRef &r_image)
{
	if (p_source == source)
	{
		if (refcount == 0)
			/* UNCHECKED */ MCObjectGetHost()->CreatePattern(source, image);
		refcount++;
		r_image = image;
		return true;
	}
	else
		return false;
}

bool MCImageListNode::freeimage(MCPatternRef p_image)
{
	if (image == p_image)
	{
		refcount--;
		return true;
	}
	else
		return false;
}

bool MCImageListNode::unreferenced()
{
	return refcount == 0;
}

MCImageList::MCImageList()
{
	images = nil;
}

MCImageList::~MCImageList()
{
	while (images != NULL)
	{
		MCImageListNode *t_ptr = images->remove(images);
		delete t_ptr;
	}
}

MCPatternRef MCImageList::allocpat(uint4 id, MCObject *optr)
{
	// MW-2009-02-02: [[ Improved image search ]]
	// Search for the appropriate image object using the standard method - here we
	// use the given object context as the starting point.
	MCImage *newim;
	newim = optr -> resolveimageid(id);
	if (newim == nil)
		return nil;
	
	MCPatternRef pat = nullptr;
	MCImageListNode *tptr = images;
	if (tptr != nil)
		do
		{
			if (tptr->allocimage(newim, pat))
				return pat;
			tptr = tptr->next();
		}
	while (tptr != images);
	
	/* UNCHECKED */ tptr = new (nothrow) MCImageListNode(newim);
	tptr->appendto(images);
	/* UNCHECKED */ tptr->allocimage(newim, pat);
	return pat;
}

void MCImageList::freepat(MCPatternRef &p_image)
{
	if (p_image == nil)
		return;
	MCImageListNode *tptr = images;
	if (tptr != nil)
		do
		{
			if (tptr->freeimage(p_image))
			{
				p_image = nil;
				if (tptr->unreferenced())
				{
					tptr->remove(images);
					delete tptr;
				}
				return;
			}
			tptr = tptr->next();
		}
		while (tptr != images);
}

////////////////////////////////////////////////////////////////////////////////

static MCImageList *s_patterns;

MCPatternRef MCPatternAllocate(uint4 p_image_id, MCObject *p_object)
{
	return s_patterns -> allocpat(p_image_id, p_object);
}

void MCPatternFree(MCPatternRef& x_pattern)
{
	s_patterns -> freepat(x_pattern);
}

void MCPatternsClear(void)
{
	s_patterns = nil;
}

void MCPatternsInitialize(void)
{
	s_patterns = new (nothrow) MCImageList;
}

void MCPatternsFinalize(void)
{
	delete s_patterns;
	s_patterns = nil;
}
