/*
 * Copyright 2012 Google Inc.
 *
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#ifndef SkStippleMaskFilter_DEFINED
#define SkStippleMaskFilter_DEFINED

#include <SkMaskFilter.h>

/**
 * Simple MaskFilter that creates a screen door stipple pattern.
 */
class SK_API SkStippleMaskFilter : public SkMaskFilter {
public:
    // OXT-Beyond: p_of_whole counts the dots from the corner of the whole shape, and not
    // from that of the part of it that is drawn. (Each letter of a text has its own, always.)
    explicit SkStippleMaskFilter(bool p_of_whole = false) : INHERITED(), fOfWhole(p_of_whole) {
        fCorner.set(0, 0);
    }
    
    virtual bool filterMask(SkMask* dst, const SkMask& src,
                            const SkMatrix& matrix,
                            SkIPoint* margin) const override;
    
    // getFormat is from SkMaskFilter
    virtual SkMask::Format getFormat() const override {
        return SkMask::kA8_Format;
    }

    SK_TO_STRING_OVERRIDE()
    SK_DECLARE_PUBLIC_FLATTENABLE_DESERIALIZATION_PROCS(SkStippleMaskFilter)

private:
    bool fOfWhole;
    mutable SkIPoint fCorner;

    typedef SkMaskFilter INHERITED;
};

#endif // SkStippleMaskFilter_DEFINED
