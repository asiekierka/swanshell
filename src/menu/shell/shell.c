/**
 * Copyright (c) 2025 Adrian Siekierka
 *
 * swanshell is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version.
 *
 * swanshell is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with swanshell. If not, see <https://www.gnu.org/licenses/>.
 */

#include <nile.h>
#include <nilefs.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ws.h>
#include "shell.h"
#include "bootstub.h"
#include "cart/mcu.h"
#include "cart/rtc.h"
#include "cart/status.h"
#include "lang_gen.h"
#include "launch/launch_athena.h"
#include "launch/launch_router.h"
#include "strings.h"
#include "ui/ui.h"
#include "util/file.h"
#include "util/task/task.h"
#include "errors.h"
#include "lang.h"
#include "launch/launch.h"
#include "tokenizer.h"
#include "xmodem.h"

#define NOINLINE __attribute__((noinline))

shell_arg_buffer_t shell_arg_buffer;
uint8_t shell_task_mem[CONFIG_SHELL_TASK_MEM_SIZE];
#define shell_task ((task_t*) shell_task_mem)

#define SHELL_LINE_LENGTH 128
char shell_line[SHELL_LINE_LENGTH + 2];
uint8_t shell_line_pos;

#define SHELL_FLAG_NOT_INITIALIZED 0xFF
#define SHELL_FLAG_INTERACTIVE 0x01
uint8_t shell_flags = SHELL_FLAG_NOT_INITIALIZED;

DEFINE_STRING_LOCAL(s_line_too_long, "\r\nLine too long");
DEFINE_STRING_LOCAL(s_slash, "/");
DEFINE_STRING_LOCAL(s_new_line, "\r\n");
DEFINE_STRING_LOCAL(s_new_prompt, "\r\n> ");
DEFINE_STRING_LOCAL(s_dot_local, ".");
DEFINE_STRING_LOCAL(s_space, " ");
DEFINE_STRING_LOCAL(s_about, "about");
DEFINE_STRING_LOCAL(s_cat, "cat");
DEFINE_STRING_LOCAL(s_cd, "cd");
DEFINE_STRING_LOCAL(s_date, "date");
DEFINE_STRING_LOCAL(s_download, "download");
DEFINE_STRING_LOCAL(s_echo, "echo");
DEFINE_STRING_LOCAL(s_help, "help");
DEFINE_STRING_LOCAL(s_launch, "launch");
DEFINE_STRING_LOCAL(s_ls, "ls");
DEFINE_STRING_LOCAL(s_mkdir, "mkdir");
DEFINE_STRING_LOCAL(s_pwd, "pwd");
DEFINE_STRING_LOCAL(s_reboot, "reboot");
DEFINE_STRING_LOCAL(s_rm, "rm");
DEFINE_STRING_LOCAL(s_rmdir, "rmdir");
DEFINE_STRING_LOCAL(s_stty, "stty");
DEFINE_STRING_LOCAL(s_upload, "upload");
DEFINE_STRING_LOCAL(s_ls_size, "%10ld ");
DEFINE_STRING_LOCAL(s_ls_date, "%04d-%02d-%02d %02d:%02d ");
DEFINE_STRING_LOCAL(s_invalid_argument, "Invalid argument");
DEFINE_STRING_LOCAL(s_too_many_arguments, "Too many arguments");
DEFINE_STRING_LOCAL(s_missing_argument, "Missing argument");
DEFINE_STRING_LOCAL(s_unknown_command, "Unknown command");
DEFINE_STRING_LOCAL(s_backspace, "\x08 \x08");
DEFINE_STRING_LOCAL(s_awaiting_xmodem_transfer, "Awaiting XMODEM transfer");
DEFINE_STRING_LOCAL(s_rtc_communication_error, "RTC communication error");
DEFINE_STRING_LOCAL(s_invalid_date_format, "Invalid date format");
DEFINE_STRING_LOCAL(s_saving_file, "Saving file");

DEFINE_STRING_LOCAL(s_help_output,
"Commands:\n"
"about            \tAbout swanshell\n"
"cat <path>       \tPrint text from file at path\n"
"cd <path>        \tChange current directory to specified path\n"
"date [date]      \tQuery or change RTC date and time\n"
"download <path>  \tDownload file from storage card via XMODEM\n"
"echo <text>      \tEcho text\n"
"help             \tPrint help information\n"
"launch [path]    \tLaunch file via XMODEM or via path\n"
"ls [path]        \tList files in path\n"
"mkdir <path>     \tCreate directory at path\n"
"pwd              \tPrint current working directory\n"
"reboot           \tSoft reboot cartridge\n"
"rm <path>        \tRemove file at path\n"
"rmdir <path>     \tRemove directory at path\n"
"stty [-]echo     \tEnable/disable echo\n"
"upload <path>    \tUpload file to storage card via XMODEM\n"
);

static const char __far s_version_suffix[] = " " VERSION;

#define nile_mcu_native_cdc_write_string_const(s) mcu_native_cdc_write_sync_until_ok(s, sizeof(s)-1)
#define strcmp_const(buf,val) memcmp((buf),(val),sizeof((val)))

void nile_mcu_native_cdc_write_string(const char __far* s) {
    int last_pos = 0;
    int pos = 0;
    while (true) {
        if (s[pos] == 0 || s[pos] == 10) {
            if (last_pos != pos) {
                mcu_native_cdc_write_sync_until_ok(s + last_pos, pos - last_pos);
            }
            last_pos = pos + 1;
            if (s[pos] == 10) {
                nile_mcu_native_cdc_write_string_const(s_new_line);
            } else {
                break;
            }
        }
        pos++;
    }
}

static void shell_reset(void) {
    shell_line_pos = 0;
    shell_flags = 0;
}

static void shell_task_yield(uint16_t ret) {
    mcu_native_finish();
    task_yield(shell_task, ret);
    nile_spi_set_control(NILE_SPI_CLOCK_CART | NILE_SPI_DEV_NONE);
}

static void shell_new_prompt(void) {
    shell_line_pos = 0;
    nile_mcu_native_cdc_write_string(shell_flags & SHELL_FLAG_INTERACTIVE ? s_new_prompt : s_new_line);
}

NOINLINE static void shell_about(void) {
    nile_mcu_native_cdc_write_string(lang_keys_en[LK_NAME]);
    nile_mcu_native_cdc_write_string_const(s_version_suffix);
    nile_mcu_native_cdc_write_string_const(s_new_line);

    nile_mcu_native_cdc_write_string(lang_keys_en[LK_NAME_COPYRIGHT]);
    nile_mcu_native_cdc_write_string_const(s_new_line);
    nile_mcu_native_cdc_write_string_const(s_new_line);

    nile_mcu_native_cdc_write_string(lang_keys_en[LK_NAME_COPYRIGHT_INFO]);
}

NOINLINE static void shell_help(void) {
    nile_mcu_native_cdc_write_string(s_help_output);
}

NOINLINE static void shell_reboot(void) {
    ia16_disable_irq();
    nilefs_eject();
    nile_soft_reset();
}

void shell_print_error(int16_t result) {
    if (result == FR_OK) return;
    nile_mcu_native_cdc_write_string(error_to_string(result));
}

void shell_print_newline(void) {
    nile_mcu_native_cdc_write_string_const(s_new_line);
}

NOINLINE static int16_t shell_launch_file(char *path) {
	shell_arg_buffer.path = path;
    shell_task_yield(SHELL_RET_LAUNCH_ROUTER);
    int16_t code = shell_arg_buffer.result;
    return code == LAUNCH_ROUTER_OK_SRAM_UNCHANGED ? 0 : code;
}

NOINLINE static int16_t shell_launch_xmodem(void) {
    int16_t result = FR_OK;
    uint32_t size = 0;
    if (shell_flags & SHELL_FLAG_INTERACTIVE) {
        nile_mcu_native_cdc_write_string_const(s_awaiting_xmodem_transfer);
    }
    result = xmodem_recv_to_psram(0, &size);
    nile_mcu_native_cdc_write_string_const(s_new_line);
    if (result != FR_OK) return result;

    bootstub_data->prog.size = size;
    shell_task_yield(SHELL_RET_LAUNCH_IN_PSRAM);
    result = shell_arg_buffer.result;
    return result == LAUNCH_ROUTER_OK_SRAM_UNCHANGED ? 0 : result;
}

NOINLINE static void shell_file_callback(void *userdata, uint32_t step, uint32_t max) {
    nile_mcu_native_cdc_write_string_const(s_dot_local);
    nile_spi_set_control(NILE_SPI_CLOCK_FAST | NILE_SPI_DEV_NONE);
}

NOINLINE static void shell_upload(const char *path) {
    if (shell_flags & SHELL_FLAG_INTERACTIVE) {
        nile_mcu_native_cdc_write_string_const(s_awaiting_xmodem_transfer);
    }
    uint32_t size = 0;
    int16_t result = xmodem_recv_to_psram(0, &size);
    ws_delay_ms(10);
    nile_mcu_native_cdc_write_string_const(s_new_line);
    if (result == FR_OK) {
        FIL fp;
        nile_mcu_native_cdc_write_string_const(s_saving_file);
        nile_spi_set_control(NILE_SPI_CLOCK_FAST | NILE_SPI_DEV_NONE);
        result = f_open(&fp, path, FA_WRITE | FA_CREATE_ALWAYS);
        if (result == FR_OK) {
            result = f_write_rom_banked(&fp, 0, size, shell_file_callback, NULL, false);
            result = f_close_result(&fp, result);
        }
        nile_mcu_native_cdc_write_string_const(s_new_line);
    }
    if (result != FR_OK) {
        shell_print_error(result);
    }
    shell_task_yield(SHELL_RET_REFRESH_UI);
}

NOINLINE static bool shell_download_callback(uint8_t *buffer, void *userdata) {
    FIL *fp = (FIL*) userdata;
    unsigned int br = 0;
    nile_spi_set_control(NILE_SPI_CLOCK_FAST | NILE_SPI_DEV_NONE);
    int16_t result = f_read(fp, buffer, 128, &br);
    nile_spi_set_control(NILE_SPI_CLOCK_CART | NILE_SPI_DEV_MCU);
    if (result != FR_OK || br == 0) {
        return false;
    } else {
        if (br < 128)
            memset(buffer + br, 0, 128 - br);
        return true;
    }
}

NOINLINE static void shell_download(const char *path) {
    FIL fp;
    int16_t result = f_open(&fp, path, FA_READ | FA_OPEN_EXISTING);
    if (result == FR_OK) {
        if (shell_flags & SHELL_FLAG_INTERACTIVE) {
            nile_mcu_native_cdc_write_string_const(s_awaiting_xmodem_transfer);
        }
        result = xmodem_send(shell_download_callback, &fp);
        result = f_close_result(&fp, result);
    }
    if (result != FR_OK) {
        nile_mcu_native_cdc_write_string_const(s_new_line);
        shell_print_error(result);
    }
}

NOINLINE static void shell_cd(const char *path) {
    char buf[2];
    if (path == NULL) {
        buf[0] = '/';
        buf[1] = 0;
        path = buf;
    }
    int16_t result = f_chdir(path);
    if (result != FR_OK) {
        shell_print_error(result);
    }
    shell_task_yield(SHELL_RET_REFRESH_UI);
}

NOINLINE static void shell_mkdir(const char *path) {
    int16_t result = f_mkdir(path);
    if (result != FR_OK) {
        shell_print_error(result);
    }
    shell_task_yield(SHELL_RET_REFRESH_UI);
}

NOINLINE static void shell_rmdir(const char *path) {
    int16_t result = f_rmdir(path);
    if (result != FR_OK) {
        shell_print_error(result);
    }
    shell_task_yield(SHELL_RET_REFRESH_UI);
}

NOINLINE static void shell_pwd(void) {
    char cwd[513];
    int16_t result = f_getcwd(cwd, sizeof(cwd) - 1);
    if (result != FR_OK) {
        shell_print_error(result);
    }
    cwd[sizeof(cwd) - 1] = 0;
    nile_mcu_native_cdc_write_string(cwd);
}

NOINLINE static void shell_cat(const char *path) {
    FIL fp;
    char buf[129];
    buf[sizeof(buf) - 1] = 0;
    int16_t result = f_open(&fp, path, FA_READ | FA_OPEN_EXISTING);
    if (result == FR_OK) {
        unsigned int br;
        while (!f_eof(&fp)) {
            result = f_read(&fp, buf, sizeof(buf) - 1, &br);
            if (result != FR_OK) break;
            nile_mcu_native_cdc_write_string(buf);
        }
        result = f_close_result(&fp, result);
    }
    if (result != FR_OK) {
        nile_mcu_native_cdc_write_string_const(s_new_line);
        shell_print_error(result);
    }
}

NOINLINE static void shell_ls(char *arg) {
    DIR dp;
    FILINFO fno;
    char *path = NULL;
    bool flag_size = false;
    bool flag_date = false;
    bool flag_slash = false;
    char buf[20];
    bool parsing_flags = true;

    while (true) {
        if (arg == NULL) break;
        if (parsing_flags && arg[0] == '-') {
            if (arg[1] == '-' && arg[2] == 0) {
                parsing_flags = false;
            } else {
                char *flags = arg + 1;
                char flag;
                while ((flag = (*(flags++)))) {
                    switch (flag) {
                        case 'l': case 'g': case 'n': case 'o':
                        	flag_size = true; flag_date = true; break;
                        case 'p':
                        	flag_slash = true; break;
                        case 's':
                        	flag_size = true; break;
                    }
                }
            }
        } else {
            if (path != NULL) {
                nile_mcu_native_cdc_write_string(s_too_many_arguments);
                return;
            }
            path = arg;
        }
        arg = shell_token_next(arg);
    }

    if (path == NULL) {
        buf[0] = '.';
        buf[1] = 0;
        path = buf;
    }

    int16_t result = f_opendir(&dp, path);
    if (result == FR_OK) {
        while (true) {
    		result = f_readdir(&dp, &fno);
    		if (result != FR_OK)
                break;
    		if (fno.fname[0] == 0)
    			break;
            if (flag_size) {
                sprintf(buf, s_ls_size, fno.fsize);
                nile_mcu_native_cdc_write_string(buf);
            }
            if (flag_date) {
                sprintf(buf, s_ls_date,
                    1980 + (fno.fdate >> 9),
                    (fno.fdate >> 5) & 0xF,
                    fno.fdate & 0x1F,
                    fno.ftime >> 11,
                    (fno.ftime >> 5) & 0x3F,
                    (fno.ftime & 0x1F) << 1
                );
                nile_mcu_native_cdc_write_string(buf);
            }
            nile_mcu_native_cdc_write_string(fno.fname);
            if (flag_slash && (fno.fattrib & AM_DIR)) {
            	nile_mcu_native_cdc_write_string_const(s_slash);
            }
            nile_mcu_native_cdc_write_string_const(s_new_line);
    	}

        f_closedir(&dp);
    }
    if (result != FR_OK) {
        shell_print_error(result);
    }
}

NOINLINE static void shell_rm(const char *path) {
    int16_t result = f_unlink(path);
    if (result != FR_OK) {
        shell_print_error(result);
    }
    shell_task_yield(SHELL_RET_REFRESH_UI);
}

NOINLINE static void shell_stty(char *arg) {
	while ((arg = shell_token_next(arg))) {
		shell_token_lower(arg);

		uint16_t flag = 0;
		bool invert = false;
		if (*arg == '+') { arg++; }
		else if (*arg == '-') { invert = true; arg++; }
		if (!strcmp(arg, s_echo)) {
			flag = SHELL_FLAG_INTERACTIVE;
		}
		if (invert) {
			shell_flags &= ~flag;
		} else {
			shell_flags |= flag;
		}
	}
}

static inline bool shell_usb_active(void) {
    if (!mcu_is_native_mode()) return false;
    if (cart_status.version < CART_FW_VERSION_1_1_0) return true;
    return cart_status_mcu_info_valid() && (cart_status.mcu_info.status & NILE_MCU_NATIVE_INFO_USB_DETECT);
}

NOINLINE static bool shell_date_set(const char *text) {
    uint8_t status;
    ws_cart_rtc_datetime_t dt;

    if (nile_mcu_native_rtc_transaction_sync(WS_CART_RTC_CTRL_CMD_READ_STATUS, NULL, 0, &status, 1) < 1) {
        nile_mcu_native_cdc_write_string_const(s_rtc_communication_error);
        return false;
    }
    if (status & WS_CART_RTC_STATUS_POWER_LOST) {
        if (nile_mcu_native_rtc_transaction_sync(WS_CART_RTC_CTRL_CMD_RESET, NULL, 0, NULL, 0) < 0) {
            nile_mcu_native_cdc_write_string_const(s_rtc_communication_error);
            return false;
        }
        status = WS_CART_RTC_STATUS_24_HOUR;
        if (nile_mcu_native_rtc_transaction_sync(WS_CART_RTC_CTRL_CMD_WRITE_STATUS, &status, 1, NULL, 0) < 0) {
            nile_mcu_native_cdc_write_string_const(s_rtc_communication_error);
            return false;
        }
    }
    if (!rtc_string_to_datetime(text, &dt, status)) {
        nile_mcu_native_cdc_write_string_const(s_invalid_date_format);
        return false;
    }
    if (nile_mcu_native_rtc_transaction_sync(WS_CART_RTC_CTRL_CMD_WRITE_DATETIME, &dt, RTC_DATETIME_SIZE, NULL, 0) < 0) {
        nile_mcu_native_cdc_write_string_const(s_rtc_communication_error);
        return false;
    }
    return true;
}

NOINLINE static void shell_date_get(void) {
    char text[RTC_DATETIME_STRING_LEN+1];
    ws_cart_rtc_datetime_t dt;

    if (nile_mcu_native_rtc_transaction_sync(WS_CART_RTC_CTRL_CMD_READ_DATETIME, NULL, 0, &dt, RTC_DATETIME_SIZE) < RTC_DATETIME_SIZE) {
        nile_mcu_native_cdc_write_string_const(s_rtc_communication_error);
    } else {
        rtc_datetime_to_string(text, &dt);
        nile_mcu_native_cdc_write_string(text);
    }
}

NOINLINE static void shell_run_command(void) {
    if (shell_line_pos == 0) {
        shell_flags |= SHELL_FLAG_INTERACTIVE;
        return;
    }

    // ENTER pressed, parse line
    shell_line[shell_line_pos] = 0;
    char *arg = shell_token_start(shell_line);

    nile_mcu_native_cdc_write_string_const(s_new_line);
    if (!arg) {
        nile_mcu_native_cdc_write_string_const(s_invalid_argument);
        return;
    }

    shell_token_lower(arg);
    if (!strcmp_const(arg, s_about)) {
        shell_about();
    } else if (!strcmp_const(arg, s_cd)) {
        shell_cd(shell_token_next(arg));
    } else if (!strcmp_const(arg, s_rmdir)) {
        if (!(arg = shell_token_next(arg))) {
            nile_mcu_native_cdc_write_string_const(s_missing_argument);
            return;
        }
        shell_rmdir(arg);
    } else if (!strcmp_const(arg, s_rm)) {
        if (!(arg = shell_token_next(arg))) {
            nile_mcu_native_cdc_write_string_const(s_missing_argument);
            return;
        }
        shell_rm(arg);
    } else if (!strcmp_const(arg, s_mkdir)) {
        if (!(arg = shell_token_next(arg))) {
            nile_mcu_native_cdc_write_string_const(s_missing_argument);
            return;
        }
        shell_mkdir(arg);
    } else if (!strcmp_const(shell_line, s_help)) {
        shell_help();
    } else if (!strcmp_const(shell_line, s_reboot)) {
        shell_reboot();
    } else if (!strcmp_const(shell_line, s_ls)) {
        shell_ls(shell_token_next(arg));
    } else if (!strcmp_const(shell_line, s_launch)) {
        if ((arg = shell_token_next(arg))) {
            shell_print_error(shell_launch_file(arg));
        } else {
            shell_print_error(shell_launch_xmodem());
        }
    } else if (!strcmp_const(shell_line, s_download)) {
        if (!(arg = shell_token_next(arg))) {
            nile_mcu_native_cdc_write_string_const(s_missing_argument);
            return;
        }
        shell_download(arg);
    } else if (!strcmp_const(shell_line, s_upload)) {
        if (!(arg = shell_token_next(arg))) {
            nile_mcu_native_cdc_write_string_const(s_missing_argument);
            return;
        }
        shell_upload(arg);
    } else if (!strcmp_const(shell_line, s_echo)) {
        int i = 0;
        while ((arg = shell_token_next(arg))) {
            nile_mcu_native_cdc_write_string(arg);
            if (i++) nile_mcu_native_cdc_write_string_const(s_space);
        }
    } else if (!strcmp_const(shell_line, s_cat)) {
        if (!(arg = shell_token_next(arg))) {
            nile_mcu_native_cdc_write_string_const(s_missing_argument);
            return;
        }
        shell_cat(arg);
    } else if (!strcmp_const(shell_line, s_pwd)) {
        shell_pwd();
    } else if (!strcmp_const(shell_line, s_date)) {
        // Initial RTC communications may take longer than the default timeout to be handled.
        uint16_t old_timeout = nile_spi_get_timeout();
        nile_spi_set_timeout(2000);
        if ((arg = shell_token_next(arg))) {
            if (shell_date_set(arg)) {
                shell_date_get();
            }
        } else {
            shell_date_get();
        }
        nile_spi_set_timeout(old_timeout);
    } else if (!strcmp_const(shell_line, s_stty)) {
    	shell_stty(arg);
    } else {
        nile_mcu_native_cdc_write_string_const(s_unknown_command);
    }
}

static void shell_yield(void) {
    while (true) {
        shell_task_yield(SHELL_RET_IDLE);
        if (!shell_usb_active()) {
            shell_reset();
            while (shell_usb_active())
                shell_task_yield(SHELL_RET_IDLE);
        } else {
            return;
        }
    }
}

NOINLINE static bool shell_collect_command(void) {
    while (true) {
        shell_yield();

        mcu_native_start();
        int bytes_read = nile_mcu_native_cdc_read_sync(shell_line + shell_line_pos, 1);
        if (bytes_read > 0) {
            char c = shell_line[shell_line_pos];
            if (c == 13) {
                return true;
            } else if (c == 3) {
                // CTRL+C
                shell_flags |= SHELL_FLAG_INTERACTIVE;
                return false;
            } else if (c == 27) {
                // TOOD: ANSI escape codes
            } else if (c == 8 || c == 127) {
                // Backspace
                if (shell_line_pos > 0) {
                    if (shell_flags & SHELL_FLAG_INTERACTIVE) {
                        nile_mcu_native_cdc_write_string_const(s_backspace);
                    }
                    shell_line_pos--;
                }
            } else if (c >= 32 && c <= 126) {
                // Echo byte back
                if (shell_flags & SHELL_FLAG_INTERACTIVE) {
                    mcu_native_cdc_write_sync_until_ok(shell_line + shell_line_pos, 1);
                }

                if (shell_line_pos == SHELL_LINE_LENGTH) {
                    // line too long
                    nile_mcu_native_cdc_write_string_const(s_line_too_long);
                    return false;
                } else {
                    shell_line_pos++;
                }
            }
        }
    }
}

int shell_func(task_t *task) {
    while (true) {
        if (shell_collect_command())
            shell_run_command();
        shell_new_prompt();
    }
}

void shell_init(void) {
    shell_reset();
    task_init(shell_task_mem, sizeof(shell_task_mem), shell_func);
}

bool shell_tick(void) {
    if (shell_flags == SHELL_FLAG_NOT_INITIALIZED) return false;
    if (task_is_joined(shell_task)) return false;

    switch (task_resume(shell_task)) {
        case SHELL_RET_REFRESH_UI: return true;
        case SHELL_RET_LAUNCH_IN_PSRAM: {
        	ui_effect_select_clear();

       		launch_router_context_t ctx;
        	ctx.type = LAUNCH_ROUTER_TYPE_PSRAM;
         	ctx.flags = LAUNCH_ROUTER_USE_SERIAL_OUT;
          	ctx.psram.size = bootstub_data->prog.size;
            shell_arg_buffer.result = launch_router_psram(&ctx);
        } return true;
        case SHELL_RET_LAUNCH_ROUTER: {
       		ui_effect_select_clear();

       		char *path = shell_arg_buffer.path;
	        const char *ext = (const char*) strrchr(path, '.');

			launch_router_context_t ctx;
			ctx.type = LAUNCH_ROUTER_TYPE_FILE;
			ctx.flags = LAUNCH_ROUTER_USE_SERIAL_OUT;
			ctx.file.path = path;
			ctx.file.ext = ext;
	        shell_arg_buffer.result = launch_router_file(&ctx);
        } return true;
        default: return false;
    }
}
