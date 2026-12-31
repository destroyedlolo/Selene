/***
 * LCD screen impersonation
 *
 * Most of the C functions are defined in at module's level
 * (in SelLCD.c)
 */

#include "SelLCDShared.h"
#include <Selene/SelPlug-in/SelLCD/SelLCDScreen.h>
#include <Selene/SelPlug-in/SelLCD/SelLCDSubSurface.h>
#include <Selene/SelPlug-in/SelLCD/SelLCDSurface.h>

#include <errno.h>	/* EBUSY */
#include <stdlib.h>	/* malloc() */
#include <assert.h>
#include <string.h>

struct SGS_callbacks cb_screen;

static struct SelLCDScreenLua *checkSelLCDScreen(lua_State *L){
	void *r = slcd_selLua->testudata(L, 1, "SelLCDScreen");
	luaL_argcheck(L, r != NULL, 1, "'SelLCDScreen' expected");

	return (struct SelLCDScreenLua *)r;
}

static int lcdl_Shutdown(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);

	slcd_selLCD.Shutdown(lcd->storage);

	return 0;
}

static int lcdl_Backlight(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);
	bool bl = lua_toboolean(L, 2);

	slcd_selLCD.Backlight(lcd->storage, bl);

	return 0;
}

static int lcdl_DisplayCtl(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);
	bool screen = lua_toboolean(L, 2);
	bool cursor = lua_toboolean(L, 3);
	bool blink = lua_toboolean(L, 4);

	slcd_selLCD.DisplayCtl(lcd->storage, screen, cursor, blink);

	return 0;
}

static int lcdl_EntryCtl(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);
	bool inc = lua_toboolean(L, 2);
	bool shift = lua_toboolean(L, 3);

	slcd_selLCD.EntryCtl(lcd->storage, inc, shift);

	return 0;
}

static int lcdl_SetTiming(lua_State *L){
/**
 * @brief Set LCD timming
 *
 *	It's an optimisation function. Default value are safe, yours are ...
 * on your hand only.
 *
 * @function SetTiming
 * @param E timing in microsecond
 * @param process timing in microsecond
 */
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);
	lcd->storage->clock_pulse = luaL_checkinteger(L, 2);
	lcd->storage->clock_process = luaL_checkinteger(L, 3);

#ifdef DEBUG
	slcd_selLog->Log('T', "SelLCD.SetTiming(%p, %ld, %ld)", lcd->storage, lcd->storage->clock_pulse, lcd->storage->clock_process);
#endif

	return 0;
}

static int lcdl_SetDDRAM(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);
	uint8_t pos = slcd_optrange(L, 2, 0x7f);

	slcd_selLCD.SetDDRAM(lcd->storage, pos);

	return 0;
}

static int lcdl_SetSize(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);
	uint32_t w = luaL_checkinteger(L, 2);
	uint32_t h = luaL_checkinteger(L, 3);

	luaL_argcheck(L, w >= 1 && w <= 255, 2, "width must be in [1, 255]");
	luaL_argcheck(L, h >= 1 && h <= 255, 3, "height must be in [1, 255]");

	slcd_selLCD.SetSize(lcd->storage, w,h);

	return 0;
}

static int lcdl_bClear(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);
	slcd_selLCD.bClear(lcd->storage);

	return 0;
}

static int lcdl_bWriteString(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);
	const char *s = luaL_checkstring(L, 2);

	slcd_selLCD.bWriteString(lcd->storage, s);

	return 0;
}

static int lcdl_SetChar(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);
	lua_Integer nchar = luaL_checkinteger(L, 2);
	luaL_argcheck(L, nchar >= 0 && nchar <= 7, 2, "custom character number must be in [0, 7]");

	if(!lua_istable(L, 3))
		luaL_error(L, "SetChar() 3rd argument is expected to be an array of strings");

	size_t nrows = lua_rawlen(L,3);
	if(nrows > 8)	/* Otherwise, would overwrite next character */
		nrows = 8;

	cb_screen.Lock(&lcd->storage->primary.obj, false);
	slcd_selLCD.SetCGRAM(lcd->storage, nchar);

	for(size_t i=0; i<nrows; i++){
		lua_rawgeti(L, 3, i+1);
		const char *pat = luaL_checkstring(L, -1);

		uint8_t v=0;
		for(;*pat;pat++){
			v <<=1;
			if(*pat!=' ' && *pat!='0')
				v |= 1;
		}
		lua_pop(L,1);

		slcd_selLCD.SendData(lcd->storage, v);
	}

		/* Back to DDRAM : otherwise next data would go to CGRAM */
	slcd_selLCD.SetCursor(lcd->storage, lcd->storage->primary.cursor.x, lcd->storage->primary.cursor.y);
	cb_screen.Unlock(&lcd->storage->primary.obj);

	return 0;
}

static int lcdl_Refresh(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);

	slcd_selLCD.Refresh(lcd->storage);

	return 0;
}

static int lcdl_dump(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);

	slcd_selLCD.DumpBuffers(lcd->storage);

	return 0;
}

static int lcdl_setautodump(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);
	bool v = lua_toboolean(L, 2);

	slcd_selLCD.setAutoDump(lcd->storage, v);

	return 0;
}

static int lcdl_Surface(lua_State *L){
	struct SelLCDScreenLua *lcd = checkSelLCDScreen(L);
	uint8_t x = slcd_optrange(L, 2, 255);
	uint8_t y = slcd_optrange(L, 3, 255);
	uint8_t w = slcd_optrange(L, 4, 255);
	uint8_t h = slcd_optrange(L, 5, 255);

	struct SelLCDSurface *srf = (struct SelLCDSurface *)lcd->storage->primary.obj.cb->Surface(&lcd->storage->primary.obj, x,y, w,h, lcd->storage->primary.obj.cb->getPrimary(&lcd->storage->primary.obj));
	if(!srf)
		return 0;

	struct SelLCDSurfaceLua *srfl = (struct SelLCDSurfaceLua *)lua_newuserdata(L, sizeof(struct SelLCDSurfaceLua));
	srfl->storage = srf;

	luaL_getmetatable(L, "SelLCDSurface");
	lua_setmetatable(L, -2);

	return 1;
}

const struct luaL_Reg LCDScreenMethods[] = {
	{"Shutdown", lcdl_Shutdown},
	{"Backlight", lcdl_Backlight},
	{"DisplayCtl", lcdl_DisplayCtl},
	{"EntryCtl", lcdl_EntryCtl},
	{"SetDDRAM", lcdl_SetDDRAM},
	{"SetTiming", lcdl_SetTiming},
	{"SetSize", lcdl_SetSize},
	{"bClear", lcdl_bClear},
	{"bWriteString", lcdl_bWriteString},
	{"SetChar", lcdl_SetChar},
	{"Surface", lcdl_Surface},
	{"Refresh", lcdl_Refresh},
	{"Dump", lcdl_dump},
	{"SetAutoDump", lcdl_setautodump},
	{NULL, NULL}    /* End of definition */
};

static const char * const LuaName(){
	return "SelLCDScreen";
}

static bool lcdscr_Lock(struct SelLCDScreen *scr, bool heavy){
		/* Try to lock the mutex */
	if(pthread_mutex_trylock(&scr->mutex) == EBUSY){
			/* Wait to get the lock */
		pthread_mutex_lock(&scr->mutex);

			/* Lets the previous operation (the only that acquired
			 * the lock), to finish
			 */
		if(heavy)
			usleep(1520);	/* 1.52 ms */
		else
			usleep(37);		/* 37 us */
	}

	return true;
}

static bool lcdscr_Unlock(struct SelLCDScreen *scr){
	pthread_mutex_unlock(&scr->mutex);
	return true;
}

static bool lcdscr_setCursor(struct SelLCDScreen *scr, uint32_t x, uint32_t y){
	/* Public (Lua) entry point : a command is sent to the controller,
	 * so it has to be protected against concurrent access.
	 * (internal calls, already locked, use slcd_selLCD.SetCursor directly)
	 */
	if(x > 255 || y > 255)
		return false;

	lcdscr_Lock(scr, false);
	bool ret = slcd_selLCD.SetCursor(scr, x, y);
	lcdscr_Unlock(scr);

	return ret;
}

bool lcdscr_AllocBuff(struct SelLCDScreen *scr){
#ifdef DEBUG
	slcd_selLog->Log('D', "Buffers allocation");
#endif

		/* Free existing buffers */
	if(scr->working_buffer){
		free(scr->working_buffer);
		scr->working_buffer = NULL;	/* Only if there is a failure afterward */
	}
	if(scr->screen_buffer){
		free(scr->screen_buffer);
		scr->screen_buffer = NULL;	/* Only if there is a failure afterward */
	}

	if(!scr->primary.w || !scr->primary.h)
		return false;

	scr->working_buffer = malloc(scr->primary.w * scr->primary.h);
	assert(scr->working_buffer);
	scr->screen_buffer =  malloc(scr->primary.w * scr->primary.h);
	assert(scr->screen_buffer);

		/* Working buffer starts empty (otherwise, garbage would be
		 * displayed at first refresh)
		 */
	memset(scr->working_buffer, ' ', scr->primary.w * scr->primary.h);

		/* Only to avoid garbages in this buffer.
		 * As it's very unlikely to feed a screen with 0 (clear() is writing
		 * spaces), it will force a full refresh at first ... unlike
		 * we are Clear()ing first.
		 */
	memset(scr->screen_buffer, 0, scr->primary.w * scr->primary.h);

	return(scr->working_buffer && scr->screen_buffer);
}

void initSelLCDScreenCallBacks(){
	slcd_selCore->initGenericSurfaceCallBacks(&cb_screen);

	cb_screen.LuaObjectName = LuaName;

		/* It's the physical screen, so mostly wrappers to the module */
	cb_screen.getSize = (bool (*)(struct SelGenericSurface *, uint32_t *, uint32_t *))slcd_selLCD.GetSize;
	cb_screen.Home = (bool (*)(struct SelGenericSurface *))slcd_selLCD.Home;
	cb_screen.subSurface = (struct SelGenericSurface *(*)(struct SelGenericSurface *, uint32_t,  uint32_t,  uint32_t,  uint32_t, void *))lcdss_subSurface;
	cb_screen.Surface = (struct SelGenericSurface *(*)(struct SelGenericSurface *, uint32_t,  uint32_t,  uint32_t,  uint32_t, void *))lcdss_Surface;
	cb_screen.getPrimary = (void *(*)(struct SelGenericSurface *))lcdss_getPrimary;
	cb_screen.getParent = (void *(*)(struct SelGenericSurface *))lcdss_getParent;

	cb_screen.setCursor = (bool (*)(struct SelGenericSurface *, uint32_t, uint32_t))lcdscr_setCursor;
	cb_screen.inSurface = (bool (*)(struct SelGenericSurface *, uint32_t,  uint32_t))lcdss_inSurface;
	cb_screen.Clear = (bool (*)(struct SelGenericSurface *))slcd_selLCD.Clear;
	cb_screen.WriteString = (bool (*)(struct SelGenericSurface *, const char *))slcd_selLCD.WriteString;

	cb_screen.Lock = (bool (*)(struct SelGenericSurface *, bool))lcdscr_Lock;		/* Lock on physical screen */
	cb_screen.Unlock = (bool (*)(struct SelGenericSurface *))lcdscr_Unlock;	/* Lock on physical screen */

	cb_screen.AllocateBuffer = (bool (*)(struct SelGenericSurface *))lcdscr_AllocBuff;
	cb_screen.Refresh = (bool (*)(struct SelGenericSurface *))slcd_selLCD.Refresh;
	cb_screen.Dump = (bool (*)(struct SelGenericSurface *))slcd_selLCD.DumpBuffers;
	cb_screen.bSet = (void (*)(struct SelGenericSurface *, const char, struct SelCoordinate *))slcd_selLCD.bSet;
}

void initSelLCDScreen(struct SelLCDScreen *lcd){
		/* Default timings */
	lcd->clock_pulse = 500;
	lcd->clock_process = 4100;

	pthread_mutex_init(&lcd->mutex, NULL);

	lcd->working_buffer = lcd->screen_buffer = NULL;
	lcd->autoDump = false;

	initSharedSurface(&lcd->primary,
		NULL,	/* No parent, we're primary */
		0,0,	/* let's guess the size */
		0,0,	/* no margin */
		lcd		/* We are the screen */
	);

	lcd->primary.obj.cb = &cb_screen;
	lcd->primary.obj.cb->AllocateBuffer(&lcd->primary.obj);
}
