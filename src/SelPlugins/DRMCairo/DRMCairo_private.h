/* DRMCairo_private.h
 *
 *	SelDRMCairo private definitions
 *
 * Have a look and respect Selene Licence.
 */

#ifndef DRMC_PRIVATE_H
#define DRMC_PRIVATE_H

#include <Selene/SelPlug-in/SelDRMCairo/SelDRMCairo.h>
#include <Selene/SeleneCore.h>
#include <Selene/SelLog.h>

#include <xf86drm.h>
#include <xf86drmMode.h>

extern struct SelDRMCairo sdrmc_selDRMCairo;
extern struct SelLog *sdrmc_selLog;
extern struct SelLua *sdrmc_selLua;

	/* selDRMScreen's */
extern void _init_SelDRMCScreen();
extern void _register_SelDRMCScreen(lua_State *);

#endif
