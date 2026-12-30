/* Copyright (C) 2016 LiveCode Ltd.
 
 This file is part of LiveCode.
 
 LiveCode is free software; you can redistribute it and/or modify it under
 the terms of the GNU General Public License v3 as published by the Free
 Software Foundation.
 
 LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
 WARRANTY; without even the implied warranty of MERCHANTABILITY or
 FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
 for more details.
 
 You should have received a copy of the GNU General Public License
 along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "card.h"
#include "context.h"
#include "dispatch.h"
#include "globals.h"
#include "graphics_util.h"
#include "inputstate.h"
#include "player.h"
#include "player-controller.h"
#include "player-popups.h"
#include "stack.h"
#include "templateobjects.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

// The windows that open from the controller of a player on macOS and Windows. Each is a stack with
// a card that a script never sees

class MCPlayerVolumePopup: public MCStack
{
public:
    MCPlayerVolumePopup(void)
    {
        setname_cstring("Player Volume");
        state |= CS_NO_MESSAGES;
        
        cards = NULL;
        cards = MCTemplatesGetCard()->clone(False, False);
        cards->setparent(this);
        cards->setstate(True, CS_NO_MESSAGES);
        
        parent = nil;
        
        m_font = nil;
        
        m_player = nil;
    }
    
    ~MCPlayerVolumePopup(void)
    {
    }
    
    // This will be called when the stack is closed, either directly
    // or indirectly if the popup is cancelled by clicking outside
    // or pressing escape.
    void close(void)
    {
        MCStack::close();
        MCdispatcher -> removemenu();
        if (m_player != nil)
            m_player -> popup_closed();
    }
    
    // This is called to render the stack.
    void render(MCContext *dc, const MCRectangle& dirty)
    {
        // draw the volume control content here.
        MCGContextRef t_gcontext = nil;
        dc -> lockgcontext(t_gcontext);
        
        drawControllerVolumeBarButton(t_gcontext, dirty);
        drawControllerVolumeWellButton(t_gcontext, dirty);
        drawControllerVolumeAreaButton(t_gcontext, dirty);
        drawControllerVolumeSelectorButton(t_gcontext, dirty);
        dc -> unlockgcontext(t_gcontext);
    }
    void drawControllerVolumeBarButton(MCGContextRef p_gcontext, const MCRectangle& dirty)
    {
        MCRectangle t_volume_bar_rect = dirty;
        MCGContextAddRectangle(p_gcontext, MCRectangleToMCGRectangle(t_volume_bar_rect));
        MCGContextSetFillRGBAColor(p_gcontext, (m_player -> getcontrollerfontcolor() . red / 255.0) / 257.0, (m_player -> getcontrollerfontcolor() . green / 255.0) / 257.0, (m_player -> getcontrollerfontcolor() . blue / 255.0) / 257.0, 1.0f);
        MCGContextFill(p_gcontext);
    }
    
    void drawControllerVolumeWellButton(MCGContextRef p_gcontext, const MCRectangle& dirty)
    {
        MCRectangle t_volume_well;
        t_volume_well = getVolumeBarPartRect(dirty, kMCPlayerControllerPartVolumeWell);
        
        MCGBitmapEffects t_effects = MCGBitmapEffects();
        t_effects . has_inner_shadow = true;
		
        MCGShadowEffect t_inner_shadow;
        t_inner_shadow . color = MCGColorMakeRGBA(0.0f, 0.0f, 0.0f, 56.0 / 255.0);
        t_inner_shadow . blend_mode = kMCGBlendModeClear;
        t_inner_shadow . size = 0;
        t_inner_shadow . spread = 0;
        
        MCGFloat t_x_offset, t_y_offset;
        int t_distance = t_volume_well . width / 5;
        // Make sure we always have an inner shadow
        if (t_distance == 0)
            t_distance = 1;
        
        MCGraphicsContextAngleAndDistanceToXYOffset(235, t_distance, t_x_offset, t_y_offset);
        t_inner_shadow . x_offset = t_x_offset;
        t_inner_shadow . y_offset = t_y_offset;
        t_inner_shadow . knockout = false;
        
        t_effects . inner_shadow = t_inner_shadow;
        
        MCGContextSetFillRGBAColor(p_gcontext, 0.0f, 0.0f, 0.0f, 1.0f);
        MCGContextSetShouldAntialias(p_gcontext, true);
        
        MCGRectangle t_rounded_rect = MCRectangleToMCGRectangle(t_volume_well);
        
        MCGContextAddRoundedRectangle(p_gcontext, t_rounded_rect, MCGSizeMake(30, 30));
        MCGContextBeginWithEffects(p_gcontext, t_rounded_rect, t_effects);
        MCGContextFill(p_gcontext);
        
        /////////////////////////////////////////
        /* TODO: Update this ugly way of adding the inner shadow 'manually' */
        MCRectangle t_shadow = MCRectangleMake(t_volume_well . x + t_volume_well . width - 2, t_volume_well . y + 1, 2, t_volume_well . height - 2);
        
        MCGContextSetShouldAntialias(p_gcontext, true);
        
        MCGContextSetFillRGBAColor(p_gcontext, 56.0 / 255.0, 56.0 / 255.0, 56.0 / 255.0, 1.0f); // GRAY
        MCGRectangle t_shadow_rect = MCRectangleToMCGRectangle(t_shadow);
        
        MCGContextAddRoundedRectangle(p_gcontext, t_shadow_rect, MCGSizeMake(10, 10));
        
        MCGContextFill(p_gcontext);
        ////////////////////////////////////////
        
        MCGContextEnd(p_gcontext);
    }
    
    void drawControllerVolumeAreaButton(MCGContextRef p_gcontext, const MCRectangle& dirty)
    {
        MCRectangle t_volume_area;
        t_volume_area = getVolumeBarPartRect(dirty, kMCPlayerControllerPartVolumeArea);
        // Adjust to look prettier
        t_volume_area . x ++;
        t_volume_area . width -= 2;
        
        MCGContextSetFillRGBAColor(p_gcontext, (m_player -> getcontrollermaincolor() . red / 255.0) / 257.0, (m_player -> getcontrollermaincolor() . green / 255.0) / 257.0, (m_player -> getcontrollermaincolor() . blue / 255.0) / 257.0, 1.0f);
        
        MCGRectangle t_grect = MCRectangleToMCGRectangle(t_volume_area);
        MCGContextAddRoundedRectangle(p_gcontext, t_grect, MCGSizeMake(30, 30));
        MCGContextFill(p_gcontext);
    }
    
    void drawControllerVolumeSelectorButton(MCGContextRef p_gcontext, const MCRectangle& dirty)
    {
        MCRectangle t_volume_selector_rect = getVolumeBarPartRect(dirty, kMCPlayerControllerPartVolumeSelector);
        
        MCAutoMallocPointer<MCGColor> t_colors;
        MCAutoMallocPointer<MCGFloat> t_stops;
        setRamp(&t_colors, &t_stops);
        
        MCGAffineTransform t_transform;
        float origin_x = t_volume_selector_rect.x + t_volume_selector_rect.width / 2.0;
        float origin_y = t_volume_selector_rect.y + t_volume_selector_rect.height;
        float primary_x = t_volume_selector_rect.x + t_volume_selector_rect.width / 2.0;
        float primary_y = t_volume_selector_rect.y;
        float secondary_x = t_volume_selector_rect.x - t_volume_selector_rect.width / 2.0;
        float secondary_y = t_volume_selector_rect.y + t_volume_selector_rect.height;
        
        setTransform(t_transform, origin_x, origin_y, primary_x, primary_y, secondary_x, secondary_y);
        
        MCGContextSetFillGradient(p_gcontext, kMCGGradientFunctionLinear, *t_stops, *t_colors, 3, false, false, 1, t_transform, kMCGImageFilterNone);
        
        MCGContextSetShouldAntialias(p_gcontext, true);
        MCGContextAddArc(p_gcontext, MCRectangleScalePoints(t_volume_selector_rect, 0.5, 0.5), MCGSizeMake(0.7 * t_volume_selector_rect . width, 0.7 * t_volume_selector_rect . height), 0, 0, 360);
        
        MCGContextFill(p_gcontext);
    }
    
    
    MCRectangle getVolumeBarPartRect(const MCRectangle& p_volume_bar_rect, int p_part)
    {
        switch (p_part)
        {
                
            case kMCPlayerControllerPartVolumeWell:
            {
                int32_t t_width = CONTROLLER_HEIGHT / 5;
                
                int32_t t_x_offset = (p_volume_bar_rect . width - t_width) / 2;
                
                return MCRectangleMake(p_volume_bar_rect . x + t_x_offset, p_volume_bar_rect . y + t_x_offset, t_width, p_volume_bar_rect . height - 2 * t_x_offset);
            }
                break;
            case kMCPlayerControllerPartVolumeArea:
            {
                MCRectangle t_volume_well_rect = getVolumeBarPartRect(p_volume_bar_rect, kMCPlayerControllerPartVolumeWell);
                MCRectangle t_volume_selector_rect = getVolumeBarPartRect(p_volume_bar_rect, kMCPlayerControllerPartVolumeSelector);
                int32_t t_bar_width = t_volume_well_rect . width;
                
                // Adjust y by 2 pixels
                return MCRectangleMake(t_volume_well_rect. x , t_volume_selector_rect . y + 2 , t_bar_width, t_volume_well_rect . y + t_volume_well_rect . height - t_volume_selector_rect . y - 4);
            }
                break;
                
            case kMCPlayerControllerPartVolumeSelector:
            {
                MCRectangle t_volume_well_rect = getVolumeBarPartRect(p_volume_bar_rect, kMCPlayerControllerPartVolumeWell);
                
                // The width and height of the volumeselector are p_volume_bar_rect . width / 2
                int32_t t_actual_height = t_volume_well_rect . height - p_volume_bar_rect . width / 2;
                
                int32_t t_x_offset = p_volume_bar_rect . width / 4;
                
                return MCRectangleMake(p_volume_bar_rect . x + t_x_offset , t_volume_well_rect . y + t_volume_well_rect . height - t_actual_height * m_player -> getloudness() / 100 - p_volume_bar_rect . width / 2, p_volume_bar_rect . width / 2, p_volume_bar_rect . width / 2 );
            }
                break;
        }
        
        return MCRectangleMake(0, 0, 0, 0);
    }
    
    int getvolumerectpart(int x, int y)
    {
    
        if (MCU_point_in_rect(getVolumeBarPartRect(m_volume_rect, kMCPlayerControllerPartVolumeSelector), x, y))
            return kMCPlayerControllerPartVolumeSelector;
        
        else if (MCU_point_in_rect(getVolumeBarPartRect(m_volume_rect, kMCPlayerControllerPartVolumeWell), x, y))
            return kMCPlayerControllerPartVolumeWell;
        
        else if (MCU_point_in_rect(m_volume_rect, x, y))
            return kMCPlayerControllerPartVolumeBar;
        
        else
            return kMCPlayerControllerPartUnknown;
    }

    // Mouse handling methods are similar to the control ones.
    
    Boolean mdown(uint2 which)
    {
        int t_part;
        t_part = getvolumerectpart(MCInputGetMouseX(), MCInputGetMouseY());
        
        switch(t_part)
        {
            case kMCPlayerControllerPartVolumeSelector:
            {
                m_grabbed_part = t_part;
            }
                break;
                
            case kMCPlayerControllerPartVolumeWell:
            case kMCPlayerControllerPartVolumeBar:
            {
                MCRectangle t_volume_well;
                t_volume_well = getVolumeBarPartRect(m_volume_rect, kMCPlayerControllerPartVolumeWell);
                int32_t t_new_volume, t_height;
                
                t_height = t_volume_well . height;
                t_new_volume = (t_volume_well . y + t_volume_well . height - MCInputGetMouseY()) * 100 / (t_height);
                
                if (t_new_volume < 0)
                    t_new_volume = 0;
                if (t_new_volume > 100)
                    t_new_volume = 100;
                
                m_player -> updateloudness(t_new_volume);
                m_player -> setloudness();
                m_player -> layer_redrawall();
                dirtyall();
            }
                break;
                
            default:
				// click outside control area - close popup
				close();
                break;
        }
        return True;
    }
    
    // PM-2014-10-24 [[ Bug 13751 ]] Make sure the correct mup() is called on the volume selector
    Boolean mup(uint2 which, bool release)
    {
        m_grabbed_part = kMCPlayerControllerPartUnknown;
        return True;
    }
    
    Boolean mfocus(int2 x, int2 y)
    {
        MCInputSetMouseLoc(x, y);
        switch(m_grabbed_part)
        {
            case kMCPlayerControllerPartVolumeSelector:
            {
                MCRectangle t_volume_well;
                t_volume_well = getVolumeBarPartRect(m_volume_rect, kMCPlayerControllerPartVolumeWell);
                
                int32_t t_new_volume;
                
                t_new_volume = (t_volume_well. y + t_volume_well . height - MCInputGetMouseY() ) * 100 / (t_volume_well . height);
                
                if (t_new_volume < 0)
                    t_new_volume = 0;
                if (t_new_volume > 100)
                    t_new_volume = 100;
                
                m_player -> updateloudness(t_new_volume);
                
                m_player -> setloudness();
                m_player -> layer_redrawall();
                dirtyall();
            }
                break;
                            
            default:
                break;
        }
        
        
        return True;
    }
    
    virtual Boolean kdown(MCStringRef p_string, KeySym key)
    {
        if (key == XK_Escape)
        {
            close();
            return True;
        }
        return False;
    }
    
    //////////
    
    void openpopup(MCPlayer *p_player)
    {
        MCRectangle t_player_rect;
        t_player_rect = p_player -> getactiverect();
        
        // Compute the rect in screen coords.
        MCRectangle t_rect;
        
        MCU_set_rect(t_rect, t_player_rect . x, t_player_rect . y + t_player_rect . height - CONTROLLER_HEIGHT - 80 - 1, CONTROLLER_HEIGHT, 80);
        t_rect = MCU_recttoroot(p_player -> getstack(), t_rect);
        
        m_player = p_player;
        m_volume_rect = t_rect;
        m_volume_rect . x = m_volume_rect . y = 0;
        
        MCdispatcher -> addmenu(this);
        
        openrect(t_rect, WM_POPUP, NULL, WP_ASRECT, OP_NONE);
    }
    
private:
    MCPlayer *m_player;
    MCRectangle m_volume_rect;
    int m_grabbed_part;
};

static MCPlayerVolumePopup *s_volume_popup = nil;

//////////////////////////////////////////////////////////////////////

// PM-2014-09-01: [[ Bug 13119 ]] Added support for setting the playrate property using a scrollbar. The scrollbar appears on a popup window that opens when shift + clicking on the scrubBack/scrubForward buttons. Just as the volume popup window, it closes when clicking anywhere outside this window, or if pressing Esc key

class MCPlayerRatePopup: public MCStack
{
public:
    MCPlayerRatePopup(void)
    {
        setname_cstring("Player Rate");
        state |= CS_NO_MESSAGES;
        
        cards = NULL;
        cards = MCTemplatesGetCard()->clone(False, False);
        cards->setparent(this);
        cards->setstate(True, CS_NO_MESSAGES);
        
        parent = nil;
        
        m_font = nil;
        
        m_player = nil;
        m_grabbed_part = -1;
    }
    
    ~MCPlayerRatePopup(void)
    {
    }
    
    // This will be called when the stack is closed, either directly
    // or indirectly if the popup is cancelled by clicking outside
    // or pressing escape.
    void close(void)
    {
        MCStack::close();
        MCdispatcher -> removemenu();
        // TODO: This popup_closed is for the volume, not the rate
        if (m_player != nil)
            m_player -> popup_closed();
    }
    
    // This is called to render the stack.
    void render(MCContext *dc, const MCRectangle& dirty)
    {
        // draw the rate control content here.
        MCGContextRef t_gcontext = nil;
        dc -> lockgcontext(t_gcontext);
        
        drawControllerRateBarButton(t_gcontext, dirty);
        drawControllerRateWellButton(t_gcontext, dirty);
        drawControllerRateSelectorButton(t_gcontext, dirty);
        dc -> unlockgcontext(t_gcontext);
    }
    void drawControllerRateBarButton(MCGContextRef p_gcontext, const MCRectangle& dirty)
    {
        MCRectangle t_rate_bar_rect = dirty;
        MCGContextAddRectangle(p_gcontext, MCRectangleToMCGRectangle(t_rate_bar_rect));
        MCGContextSetFillRGBAColor(p_gcontext, (m_player -> getcontrollermaincolor() . red / 255.0) / 257.0, (m_player -> getcontrollermaincolor() . green / 255.0) / 257.0, (m_player -> getcontrollermaincolor() . blue / 255.0) / 257.0, 1.0f);
        MCGContextFill(p_gcontext);
    }
    
    void drawControllerRateWellButton(MCGContextRef p_gcontext, const MCRectangle& dirty)
    {
        MCRectangle t_rate_well;
        t_rate_well = getRateBarPartRect(dirty, kMCPlayerControllerPartRateWell);
        
        MCGBitmapEffects t_effects = MCGBitmapEffects();
        t_effects . has_inner_shadow = true;

        MCGShadowEffect t_inner_shadow;
        t_inner_shadow . color = MCGColorMakeRGBA(0.0f, 0.0f, 0.0f, 56.0 / 255.0);
        t_inner_shadow . blend_mode = kMCGBlendModeClear;
        t_inner_shadow . size = 0;
        t_inner_shadow . spread = 0;
        
        MCGFloat t_x_offset, t_y_offset;
        int t_distance = t_rate_well . width / 5;
        // Make sure we always have an inner shadow
        if (t_distance == 0)
            t_distance = 1;
        
        MCGraphicsContextAngleAndDistanceToXYOffset(235, t_distance, t_x_offset, t_y_offset);
        t_inner_shadow . x_offset = t_x_offset;
        t_inner_shadow . y_offset = t_y_offset;
        t_inner_shadow . knockout = false;
        
        t_effects . inner_shadow = t_inner_shadow;
        
        MCGContextSetFillRGBAColor(p_gcontext, 0.0f, 0.0f, 0.0f, 1.0f);
        MCGContextSetShouldAntialias(p_gcontext, true);
        
        MCGRectangle t_rounded_rect = MCRectangleToMCGRectangle(t_rate_well);
        
        MCGContextAddRoundedRectangle(p_gcontext, t_rounded_rect, MCGSizeMake(30, 30));
        MCGContextBeginWithEffects(p_gcontext, t_rounded_rect, t_effects);
        MCGContextFill(p_gcontext);
        
        /////////////////////////////////////////
        /* TODO: Update this ugly way of adding the inner shadow 'manually' */
        MCRectangle t_shadow = MCRectangleMake(t_rate_well . x + 1, t_rate_well . y + t_rate_well . height  - 2 , t_rate_well . width - 2, 2);
        
        MCGContextSetShouldAntialias(p_gcontext, true);
        
        MCGContextSetFillRGBAColor(p_gcontext, 56.0 / 255.0, 56.0 / 255.0, 56.0 / 255.0, 1.0f); // GRAY
        MCGRectangle t_shadow_rect = MCRectangleToMCGRectangle(t_shadow);
        
        MCGContextAddRoundedRectangle(p_gcontext, t_shadow_rect, MCGSizeMake(10, 10));
        
        MCGContextFill(p_gcontext);
        ////////////////////////////////////////
        
        MCGContextEnd(p_gcontext);
    }
    

    void drawControllerRateSelectorButton(MCGContextRef p_gcontext, const MCRectangle& dirty)
    {
        MCRectangle t_rate_selector_rect = getRateBarPartRect(dirty, kMCPlayerControllerPartRateSelector);
        
        MCAutoMallocPointer<MCGColor> t_colors;
        MCAutoMallocPointer<MCGFloat> t_stops;
        setRamp(&t_colors, &t_stops);
        
        MCGAffineTransform t_transform;
        float origin_x = t_rate_selector_rect.x + t_rate_selector_rect.width / 2.0;
        float origin_y = t_rate_selector_rect.y + t_rate_selector_rect.height;
        float primary_x = t_rate_selector_rect.x + t_rate_selector_rect.width / 2.0;
        float primary_y = t_rate_selector_rect.y;
        float secondary_x = t_rate_selector_rect.x - t_rate_selector_rect.width / 2.0;
        float secondary_y = t_rate_selector_rect.y + t_rate_selector_rect.height;
        
        setTransform(t_transform, origin_x, origin_y, primary_x, primary_y, secondary_x, secondary_y);
        
        MCGContextSetFillGradient(p_gcontext, kMCGGradientFunctionLinear, *t_stops, *t_colors, 3, false, false, 1, t_transform, kMCGImageFilterNone);
        
        MCGContextSetShouldAntialias(p_gcontext, true);
        MCGContextAddArc(p_gcontext, MCRectangleScalePoints(t_rate_selector_rect, 0.5, 0.5), MCGSizeMake(0.7 * t_rate_selector_rect . width, 0.7 * t_rate_selector_rect . height), 0, 0, 360);
        
        MCGContextFill(p_gcontext);
    }
    
    
    MCRectangle getRateBarPartRect(const MCRectangle& p_rate_bar_rect, int p_part)
    {
        switch (p_part)
        {
                
            case kMCPlayerControllerPartRateWell:
            {
                int32_t t_height = 2 * CONTROLLER_HEIGHT / 5;
                
                return MCRectangleMake(p_rate_bar_rect . x + 5, p_rate_bar_rect . y + t_height, p_rate_bar_rect . width - 2 * 5, p_rate_bar_rect . height - 2 * t_height);
            }
                break;
                
            case kMCPlayerControllerPartRateSelector:
            {
                MCRectangle t_rate_well_rect = getRateBarPartRect(p_rate_bar_rect, kMCPlayerControllerPartRateWell);
                
                // The width and height of the rateselector are p_rate_bar_rect . height / 2
                int32_t t_rate_selector_width = p_rate_bar_rect . height / 2;
                
                int32_t t_y_offset = p_rate_bar_rect . height / 4;
                
                return MCRectangleMake(t_rate_well_rect . x + t_rate_well_rect . width / 2 - t_rate_selector_width / 2 + float((t_rate_well_rect . width / 2 - t_rate_selector_width / 4) * m_player -> getplayrate()) / MAX_RATE, t_y_offset, t_rate_selector_width, t_rate_selector_width);
            }
                break;
        }
        
        return MCRectangleMake(0, 0, 0, 0);
    }
    
    int getraterectpart(int x, int y)
    {
        
        if (MCU_point_in_rect(getRateBarPartRect(m_rate_rect, kMCPlayerControllerPartRateSelector), x, y))
            return kMCPlayerControllerPartRateSelector;
        
        else if (MCU_point_in_rect(getRateBarPartRect(m_rate_rect, kMCPlayerControllerPartRateWell), x, y))
            return kMCPlayerControllerPartRateWell;
        
        else if (MCU_point_in_rect(m_rate_rect, x, y))
            return kMCPlayerControllerPartRateBar;
        
        else
            return kMCPlayerControllerPartUnknown;
    }
    
    // Mouse handling methods are similar to the control ones.
    
    Boolean mdown(uint2 which)
    {
        int t_part;
        t_part = getraterectpart(MCInputGetMouseX(), MCInputGetMouseY());
        
        switch(t_part)
        {
            case kMCPlayerControllerPartRateSelector:
            {
                m_grabbed_part = t_part;
            }
                break;
                
            case kMCPlayerControllerPartRateWell:
            case kMCPlayerControllerPartRateBar:
            {
            
                MCRectangle t_part_rate_well_rect = getRateBarPartRect(m_rate_rect, kMCPlayerControllerPartRateWell);
                real8 t_new_rate;
                int32_t t_width;
                
                t_width = t_part_rate_well_rect . width;
        
                t_new_rate = MAX_RATE * float((MCInputGetMouseX() - (t_part_rate_well_rect . x + t_part_rate_well_rect . width / 2 ) ) )/ (t_width / 2);
                
                m_player -> updateplayrate(t_new_rate);
                m_player -> setplayrate();
                m_player -> layer_redrawall();
                dirtyall();
            }
                break;
                
            default:
                break;
        }
        return True;
    }
    
    Boolean mup(uint2 which, bool release)
    {
        // PM-2014-09-30: [[ Bug 13119 ]] Make sure a playRateChanged message is sent when the mouse is up/released, but not when creating the ratepopup
        if (m_grabbed_part != -1)
            m_player -> timer(MCM_play_rate_changed,nil);
        m_grabbed_part = kMCPlayerControllerPartUnknown;
        return True;
    }
    
    Boolean mfocus(int2 x, int2 y)
    {
        MCInputSetMouseLoc(x, y);
        switch(m_grabbed_part)
        {
            case kMCPlayerControllerPartRateSelector:
            {
                MCRectangle t_part_rate_well_rect = getRateBarPartRect(m_rate_rect, kMCPlayerControllerPartRateWell);
                real8 t_new_rate;
                int32_t t_width;
                
                t_width = t_part_rate_well_rect . width;
                
                t_new_rate = MAX_RATE * float((MCInputGetMouseX() - (t_part_rate_well_rect . x + t_part_rate_well_rect . width / 2 ) ) )/ (t_width / 2);
                
                m_player -> updateplayrate(t_new_rate);
                m_player -> setplayrate();
                m_player -> layer_redrawall();
                dirtyall();
            }
                break;
                
            default:
                break;
        }
        
        
        return True;
    }
    
    virtual Boolean kdown(MCStringRef p_string, KeySym key)
    {
        if (key == XK_Escape)
        {
            close();
            return True;
        }
        return False;
    }
    
    //////////
    
    void openpopup(MCPlayer *p_player)
    {
        MCRectangle t_player_rect;
        t_player_rect = p_player -> getactiverect();
        
        // Compute the rect in screen coords.
        MCRectangle t_rect;
        
        MCU_set_rect(t_rect, t_player_rect . x + t_player_rect . width - 2 * CONTROLLER_HEIGHT, t_player_rect . y + t_player_rect . height - CONTROLLER_HEIGHT, 2 * CONTROLLER_HEIGHT, CONTROLLER_HEIGHT);
        t_rect = MCU_recttoroot(p_player -> getstack(), t_rect);
        
        m_player = p_player;
        m_rate_rect = t_rect;
        m_rate_rect . x = m_rate_rect . y = 0;
        
        MCdispatcher -> addmenu(this);
        
        openrect(t_rect, WM_POPUP, NULL, WP_ASRECT, OP_NONE);
    }
    
private:
    MCPlayer *m_player;
    MCRectangle m_rate_rect;
    int m_grabbed_part;
};

static MCPlayerRatePopup *s_rate_popup = nil;

////////////////////////////////////////////////////////////////////////////////

// Players open and close them by an interface (player-popups.h)

namespace
{

class EnginePlayerPopups : public MCPlayerPopups
{
public:
	void OpenVolume(MCPlayer *p_player) override
	{
		if (s_volume_popup == nil)
		{
			s_volume_popup = new (nothrow) MCPlayerVolumePopup;
			s_volume_popup -> setparent(MCdispatcher);
			MCdispatcher -> add_transient_stack(s_volume_popup);
		}

		s_volume_popup -> openpopup(p_player);
	}

	void CloseVolume(void) override
	{
		if (s_volume_popup != nil)
			s_volume_popup -> close();
	}

	void OpenRate(MCPlayer *p_player) override
	{
		if (s_rate_popup == nil)
		{
			s_rate_popup = new (nothrow) MCPlayerRatePopup;
			s_rate_popup -> setparent(MCdispatcher);
			MCdispatcher -> add_transient_stack(s_rate_popup);
		}

		s_rate_popup -> openpopup(p_player);
	}
};

} // namespace

void MCEngineConnectPlayerPopups(void)
{
	static EnginePlayerPopups s_popups;
	MCPlayerSetPopups(&s_popups);
}

////////////////////////////////////////////////////////////////////////////////
