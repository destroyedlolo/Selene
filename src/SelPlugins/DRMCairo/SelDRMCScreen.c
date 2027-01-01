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
        const char *type_name = "Unknown";
		if(conn->connector_type == DRM_MODE_CONNECTOR_HDMIA)
			type_name = "HDMI-A";
		else if(conn->connector_type == DRM_MODE_CONNECTOR_HDMIB)
			type_name = "HDMI-B";
		else if(conn->connector_type == DRM_MODE_CONNECTOR_DisplayPort)
			type_name = "DP";
		else if(conn->connector_type == DRM_MODE_CONNECTOR_eDP)
			type_name = "eDP";
		else if(conn->connector_type == DRM_MODE_CONNECTOR_VGA)
			type_name = "VGA";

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
			}
		}
		if(!result->crtc_id){
			for(int j = 0; j < conn->count_encoders; ++j){
				drmModeEncoder *enc = drmModeGetEncoder(result->device_fd, conn->encoders[j]);
				if(enc){
					for(int c = 0; c < res->count_crtcs; ++c){
						if(enc->possible_crtcs & (1 << c)){
							result->crtc_id = res->crtcs[c];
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

	if(!found)
		close(result->device_fd);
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
void _register_SelDRMCScreen(lua_State *){
}

void _init_SelDRMCScreen(){

		/* Initialise callbacks */
	sdrmc_selDRMCairo.findScreen = sdrmc_findScreen;
	sdrmc_selDRMCairo.releaseScreen = sdrmc_releaseScreen;
}
