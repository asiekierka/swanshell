#include "launch/launch_router.h"
#include <string.h>
#include <wonderful.h>
#include <nilefs.h>
#include <ws.h>
#include "bootstub.h"
#include "cart/mcu.h"
#include "cart/status.h"
#include "filelist.h"
#include "lang.h"
#include "launch.h"
#include "../errors.h"
#include "../strings.h"
#include "launch/launch_athena.h"
#include "plugin/plugin.h"
#include "plugin/ui_musplay.h"
#include "plugin/vgm/vgm.h"
#include "shell/shell.h"
#include "util/bmp.h"

int16_t launch_router_psram(launch_router_context_t *ctx) {
	int16_t result;
	launch_rom_metadata_t meta;

	bootstub_data->prog.size = ctx->psram.size;

	ws_bank_with_rom0(0, {
		// Try reading as BMP
		bmp_header_t __far* bmp = MK_FP(0x2000, 0x0000);
		if (bmp_is_header_valid(bmp)) {
			return ui_bmpview(ctx);
		}

  		// Try reading as VGM
  		uint32_t magic = *((uint32_t __far*) MK_FP(0x2000, 0x0000));
		if (magic == VGM_HEADER_MAGIC) {
			result = ui_musplay(ctx);
			if (result != ERR_FILE_FORMAT_INVALID) {
				return result;
			}
		}
	});

	// Try reading as ROM
	result = launch_get_rom_metadata_psram(&meta);
	if (result == FR_OK) {
	    bootstub_data->prog.cluster = BOOTSTUB_CLUSTER_AT_PSRAM;
	    result = launch_rom_via_bootstub(&meta);
	}

	// Try reading as BFB
	if (bootstub_data->prog.size <= 65536) {
	    launch_bfb_in_psram();
	}

	mcu_reset_if_not_native();
	return result;
}

void launch_router_sync_filelist_index(launch_router_context_t *ctx) {
	ws_bank_with_flash(WS_CART_BANK_FLASH_DISABLE, {
		filelist_entry_t __far *fno = filelist_open_index(ctx->filelist.list_index);
        strncpy(ctx->file.path, fno->fno.fname, sizeof(fno->fno.fname));
        ctx->file.ext = FILELIST_ENTRY_HAS_EXTENSION(fno) ? ctx->file.path + fno->extension_loc : NULL;
	});
}

int16_t launch_router_file(launch_router_context_t *ctx) {
	int16_t code = FR_OK;
    uint16_t flags = ctx->flags;
	char *path = ctx->file.path;
    const char *ext = ctx->file.ext;

    if (ext != NULL) {
        if (!strcasecmp(ext, s_file_ext_ws) || !strcasecmp(ext, s_file_ext_wsc) || !strcasecmp(ext, s_file_ext_pc2)) {
            launch_rom_metadata_t meta;
            int16_t result = launch_get_rom_metadata(path, &meta, &bootstub_data->prog);
            if (result == FR_OK) {
                result = launch_restore_save_data(path, &meta);
                if (result == ERR_MCU_COMM_FAILED) {
                    if (flags & LAUNCH_ROUTER_USE_SERIAL_OUT) {
                        shell_print_error(result);
                        shell_print_newline();
                        result = FR_OK;
                    } else {
                        if (launch_ui_handle_mcu_comm_error(&meta))
                            result = FR_OK;
                        else
                            goto router_file_exit_no_launch;
                    }
                } else {
                    if (launch_is_battery_required(&meta)) {
                        if (cart_status_mcu_info_valid() && !cart_status_mcu_battery_ok()) {
                            if (flags & LAUNCH_ROUTER_USE_SERIAL_OUT) {
                                nile_mcu_native_cdc_write_string(lang_keys[LK_PROMPT_NO_BATTERY_TITLE]);
                                shell_print_newline();
                            } else {
                                if (!launch_ui_handle_battery_missing_error(&meta))
                                    goto router_file_exit_no_launch;
                            }
                        }
                    }
                }
                if (result == FR_OK) {
                    result = launch_rom_via_bootstub(&meta);
                }
            }

router_file_exit_no_launch:
            mcu_reset_if_not_native();
            return result;
        } else if (!strcasecmp(ext, s_file_ext_fx) || !strcasecmp(ext, s_file_ext_bin)) {
            // TODO: Do some checks on the .bin file
            return launch_athena_boot(path, 0);
        } else if (ui_musplay_matches(NULL, ext)) {
            code = ui_musplay(ctx);
        } else if (!strcasecmp(ext, s_file_ext_bmp)) {
            // SRAM corrupted by this operation
            return ui_bmpview(ctx);
        } else if (!strcasecmp(ext, s_file_ext_bfb)) {
            return launch_bfb(path);
        } else if (!strcasecmp(ext, s_file_ext_com)) {
            return launch_com(path);
        } else if (!strcasecmp(ext, s_file_ext_rom)) {
            return launch_plugin_via_ipc(s_path_plugin_uxn, path);
        } else {
            goto router_file_txtview;
        }
    } else {
router_file_txtview:
        if (flags & LAUNCH_ROUTER_USE_SERIAL_OUT) {
            return ERR_FILE_NOT_EXECUTABLE;
        } else {
            code = ui_txtview(path);
        }
    }

    return !code ? LAUNCH_ROUTER_OK_SRAM_UNCHANGED : code;
}

int16_t launch_router(launch_router_context_t *ctx) {
    if (ctx->type == LAUNCH_ROUTER_TYPE_PSRAM) {
    	return launch_router_psram(ctx);
    } else {
    	return launch_router_file(ctx);
    }
}
