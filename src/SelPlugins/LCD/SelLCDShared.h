/* Definitions shared among LCD sources */

#ifndef SELLCDSHARED_H
#define SELLCDSHARED_H

#include <Selene/SelPlug-in/SelLCD/SelLCDSharedSurface.h>
#include <Selene/SeleneCore.h>
#include <Selene/SelLog.h>

extern struct SelLCD slcd_selLCD;		/* Module */

	/* Lua methods table export shared among all objects */
extern const struct luaL_Reg LCDShared[];

extern struct SeleneCore *slcd_selCore;

	/* Read an optional Lua integer argument that has to fit in [0, max].
	 * Raises a Lua error otherwise (casting an out of range double to an
	 * unsigned integer is an undefined behaviour).
	 */
static inline lua_Integer slcd_optrange(lua_State *L, int idx, lua_Integer max){
	lua_Integer v = luaL_optinteger(L, idx, 0);
	luaL_argcheck(L, v >= 0 && v <= max, idx, "out of range");
	return v;
}

extern struct SelLog *slcd_selLog;
extern struct SelLua *slcd_selLua;

extern void initSharedSurface(struct SelLCDSharedSurface *, struct SelLCDSharedSurface *parent, uint8_t width, uint8_t height, uint8_t left, uint8_t top, struct SelLCDScreen *);

	/* Screen's */
extern const struct luaL_Reg LCDScreenMethods[];
extern void initSelLCDScreenCallBacks();		/* init surface callbacks */
extern void initSelLCDScreen(struct SelLCDScreen *);	/* initialize structure */

	/* SubSurface's */
extern struct SGS_callbacks cb_subsurface;
extern const struct luaL_Reg LCDSubSurfaceMethods[];
extern void initSelLCDSubSurfaceCallBacks();		/* init subsurface callbacks */

	/* Surface's */
struct SelLCDSurface;

extern struct SGS_callbacks cb_surface;
extern const struct luaL_Reg LCDSurfaceMethods[];
extern void initSeLLCDSurfaceCallBacks();		/* init surface callbacks */
extern void initSelLCDSurface(struct SelLCDSurface *, uint8_t width, uint8_t height, uint8_t left, uint8_t top, struct SelLCDSharedSurface *parent);	/* initialize structure */
#endif
