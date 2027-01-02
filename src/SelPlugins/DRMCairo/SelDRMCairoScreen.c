/* SelDRMCScreen
 *
 *	DRM Screen impersonation
 *
 *	Have a look and respect Selene Licence.
 */

#include <Selene/SelPlug-in/SelDRMCairo/SelDRMCairo.h>
#include <Selene/SelPlug-in/SelDRMCairo/SelDRMCairoScreen.h>
#include "DRMCairo_private.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <locale.h>

static const char* get_connector_type_name(uint32_t connector_type) {
    switch (connector_type) {
        case DRM_MODE_CONNECTOR_VGA: return "VGA";
        case DRM_MODE_CONNECTOR_DVII: return "DVI-I";
        case DRM_MODE_CONNECTOR_DVID: return "DVI-D";
        case DRM_MODE_CONNECTOR_DVIA: return "DVI-A";
        case DRM_MODE_CONNECTOR_DisplayPort: return "DP";
        case DRM_MODE_CONNECTOR_HDMIA: return "HDMI-A";
        case DRM_MODE_CONNECTOR_HDMIB: return "HDMI-B";
        case DRM_MODE_CONNECTOR_TV: return "TV";
        case DRM_MODE_CONNECTOR_eDP: return "eDP";
        case DRM_MODE_CONNECTOR_DSI: return "DSI";
        default: return "Unknown";
    }
}

static bool sdrmc_findScreen(const char *device, const char *name, struct SelDRMCairoScreen *result){
	result->device_fd = open(device, O_RDWR | O_CLOEXEC);
	if(result->device_fd < 0){
		sdrmc_selLog->Log('E', "%s : %s", device, strerror(errno));
		return false;
	}

	drmModeRes *res = drmModeGetResources(result->device_fd);
	if(!res){
		sdrmc_selLog->Log('E', "Can't get DRM resources : %s", strerror(errno));
		close(result->device_fd);
		return false;
	}

	bool found = false;

		/* Loops against connector */
	for(int i = 0; i < res->count_connectors && !found; ++i){
		drmModeConnector *conn = drmModeGetConnector(result->device_fd, res->connectors[i]);
		if(!conn)
			continue;

		if(conn->connection != DRM_MODE_CONNECTED){
			drmModeFreeConnector(conn);
			continue;	
		}

			/* Build connector name */
        const char *type_name = get_connector_type_name(conn->connector_type);
		snprintf(result->name, sizeof(result->name), "%s-%u", type_name, conn->connector_type_id);

			/* The name has been provided, do we find it ? */
		if(name != NULL && strcmp(result->name, name) != 0){
			drmModeFreeConnector(conn);
			continue;
        }

			/* Find out the CRTC */
		result->crtc_id = 0;
		if(conn->encoder_id){
			drmModeEncoder *enc = drmModeGetEncoder(result->device_fd, conn->encoder_id);
			if(enc){
				result->crtc_id = enc->crtc_id;
				drmModeFreeEncoder(enc);

					/* Update crtc_index */ 
				for(int c = 0; c < res->count_crtcs; ++c){
					if(res->crtcs[c] == result->crtc_id){
						result->crtc_index = c;
						break;
					}
				}
			}
		}
		if(!result->crtc_id){
			for(int j = 0; j < conn->count_encoders; ++j){
				drmModeEncoder *enc = drmModeGetEncoder(result->device_fd, conn->encoders[j]);
				if(enc){
					for(int c = 0; c < res->count_crtcs; ++c){
						if(enc->possible_crtcs & (1 << c)){
							result->crtc_id = res->crtcs[c];
							result->crtc_index = c;
							break;
						}
					}
					drmModeFreeEncoder(enc);
					if(result->crtc_id)
						break;
				}
			}
		}

			/* check if active and with valid mode */
		if(result->crtc_id){
			drmModeCrtc *crtc = drmModeGetCrtc(result->device_fd, result->crtc_id);
			if(crtc && crtc->mode_valid){
				result->connector_id = conn->connector_id;
				result->width = crtc->mode.hdisplay;
				result->height = crtc->mode.vdisplay;

				found = true;
			}
			if(crtc)
				drmModeFreeCrtc(crtc);
		}

		drmModeFreeConnector(conn);
	}

	drmModeFreeResources(res);

	if(!found){
		close(result->device_fd);
		result->device_fd = -1;
		return false;
	}

	if(drmSetClientCap(result->device_fd, DRM_CLIENT_CAP_UNIVERSAL_PLANES, 1) < 0)
		sdrmc_selLog->Log('E', "Failed to activate UNIVERSAL_PLANES : %s", strerror_l(errno, uselocale((locale_t)0)));

	return found;
}

static void sdrmc_releaseScreen(struct SelDRMCairoScreen *s){
	if(s->device_fd >= 0){
		close(s->device_fd);
		s->device_fd = -1;
	}
}

	/* ***
	 * Lua
	 * ***/

	/* Type's functions */

static int Open(lua_State *L){
	/** Initialise a Screen
	 *
	 * @function Open
	 * @tparam string card path (if not set /dev/dri/card0)
	 * @tparam string optional screen's name as "HDMI-A-1". If not set, the 1st active one is used
	 * @raise Fails if no active screen is found for the given card
	 * @treturn SelDCCard card
	 */

	const char *card = "/dev/dri/card0";
	if(lua_isstring(L,1))
		card = lua_tostring(L,1);

	const char *name = NULL;
	if(lua_isstring(L,2))
		name = lua_tostring(L,2);

	struct SelDRMCairoScreen *scn = malloc(sizeof(struct SelDRMCairoScreen));
	if(!scn){
		sdrmc_selLog->Log('F', "No memory to allocate SelDRMCairoScreen");
		lua_pushnil(L);
		lua_pushstring(L, "No memory");
		return 2;
	}
	memset( scn, 0, sizeof(struct SelDRMCairoScreen) );

	if(!sdrmc_findScreen(card, name, scn)){
		free(scn);
		sdrmc_selLog->Log('E', "No screen found");
		lua_pushnil(L);
		lua_pushstring(L, "No screen found");
		return 2;
	}

	struct SelDRMCairoScreen **q = lua_newuserdata(L, sizeof(struct SelDRMCairoScreen *));
	if(!q){
		/* This code is not expected to be called.
		 * It is only hear to prevent change is Lua error handling or in
		 * Selene architecture.
		 * The only case of failure is running out of memory
		 */
		sdrmc_selLog->Log('F', "No memory to allocate SelDRMCairoScreen");
		lua_pushnil(L);
		lua_pushstring(L, "No memory");
		return 2;
	}
	*q = scn;

	luaL_getmetatable(L, "SelDRMCairoScreen");
	lua_setmetatable(L, -2);

	return 1;
}

static const struct luaL_Reg SelDRMCScreenLib[] = {
	{"Open", Open},
	{NULL, NULL}    /* End of definition */
};

	/* Object's */

static struct SelDRMCairoScreen *checkSelDRMCairoScreen(lua_State *L){
	struct SelDRMCairoScreen **r = luaL_checkudata(L, 1, "SelDRMCairoScreen");
	luaL_argcheck(L, r != NULL, 1, "'SelDRMCairoScreen' expected");
	return *r;
}

static int Dump(lua_State *L){
	struct SelDRMCairoScreen *scn = checkSelDRMCairoScreen(L);

	sdrmc_selLog->Log('I', "Name : '%s'", scn->name);
	sdrmc_selLog->Log('I', "Connector : %d", scn->connector_id);
	sdrmc_selLog->Log('I', "CRTc : %d", scn->crtc_id);
	sdrmc_selLog->Log('I', "Geometry : %d x %d", scn->width, scn->height);

	return 0;
}

static int Release(lua_State *L){
	struct SelDRMCairoScreen *scn = checkSelDRMCairoScreen(L);

	sdrmc_releaseScreen(scn);

	return 0;
}

static const struct luaL_Reg SelDRMCScreenM[] = {
	{"Dump", Dump},
	{"Release", Release},
	{NULL, NULL}    /* End of definition */
};

void _register_SelDRMCScreen(lua_State *L){
	sdrmc_selLua->objFuncs( L, "SelDRMCairoScreen", SelDRMCScreenM );
	sdrmc_selLua->libCreateOrAddFuncs( L, "SelDRMCairoScreen", SelDRMCScreenLib );
}

void _init_SelDRMCScreen(){

		/* Initialise callbacks */
	sdrmc_selDRMCairo.findScreen = sdrmc_findScreen;
	sdrmc_selDRMCairo.releaseScreen = sdrmc_releaseScreen;
}
