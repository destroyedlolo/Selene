/* SelDRMCScreen
 *
 *	DRM Screen impersonation
 *
 *	Have a look and respect Selene Licence.
 */

#ifndef SEL_DCSCREEN
#define SEL_DCSCREEN

#include <Selene/SelPlug-in/SelDRMCairo/SelDRMCairo.h>

#define MAX_SELDRMSCN_NAME_LEN 32

struct SelDRMCairoScreen {
	int device_fd;

	uint32_t connector_id;
	uint32_t crtc_id;
	uint32_t crtc_index;
	uint32_t width;
	uint32_t height;
	char name[MAX_SELDRMSCN_NAME_LEN];
};


#endif
