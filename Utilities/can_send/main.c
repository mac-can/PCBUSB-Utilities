/*  -- $HeadURL: https://svn.uv-software.net/MacCAN/PCANUSB/Utilities/can_send/trunk/main.c $ --
 *
 *  project   :  CAN - Controller Area Network
 *
 *  purpose   :  CAN Sender (Linux-alike command-line utility for macOS)
 *
 *  copyright :  (c) 2025-2026 by UV Software, Berlin
 *
 *  revision  :  $Rev: 2237 $
 * 
 *  author(s) :  Uwe Vogt, UV Software
 *
 *  e-mail    :  uwe.vogt@uv-software.de
 *
 *
 *  -----------  description  --------------------------------------------
 *
 *  CAN Sender (based on macOS Library for PCAN USB Interfaces)
 *
 *  (1) Standalone version with compiled PCBUSB sources
 *
 *  This program is freeware without any warranty or support!
 *  Please note the copyright and license agreements.
 *
 *  Note: This version does not require the libPCBUSB to be installed.
 *
 *  (2) Open-source version with libPCBUSB support
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License along
 *  with this program; if not, see <https://www.gnu.org/licenses/>.
 *
 *  Note: The libPCBUSB is licensed under a freeware license without any
 *  warranty or support.  The libPCBUSB is not part of this program.
 *  It can be downloaded from <https://www.mac-can.com/>.
 *
 */
/*  -----------  version  ------------------------------------------------
 */
#include "build_no.h"
#if (OPTION_PCBUSB_STANDALONE != 0)
#define VERSION_MAJOR     0
#define VERSION_MINOR     6
#define VERSION_PATCH     3
#else
#define VERSION_MAJOR     1
#define VERSION_MINOR     2
#define VERSION_PATCH     0
#endif
#define VERSION_BUILD     BUILD_NO
#define VERSION_STRING    TOSTRING(VERSION_MAJOR) "." TOSTRING(VERSION_MINOR) "." TOSTRING(VERSION_PATCH) " (" TOSTRING(BUILD_NO) ")"
#if defined(__APPLE__)
#define PLATFORM    "macOS"
#elif defined(__linux__)
#define PLATFORM    "Linux"
#else
#error Unsupported platform
#endif
#if defined(__APPLE__)
static const char APPLICATION[] = "CAN Sender for PEAK-System PCAN USB Interfaces, Version " VERSION_STRING;
static const char COPYRIGHT[]   = "Copyright (c) 2025-2026 by Uwe Vogt, UV Software, Berlin";
#if (OPTION_PCBUSB_STANDALONE != 0)
static const char WARRANTY[]    = "This program is freeware without any warranty or support!";
static const char LICENSE[]     = "This program is freeware without any warranty or support!\n\n" \
                                  "Note: This program does not require the libPCBUSB to be installed.";
#else
static const char WARRANTY[]    = "This program comes with ABSOLUTELY NO WARRANTY!\n\n" \
                                  "This is free software, and you are welcome to redistribute it\n" \
                                  "under certain conditions; type `can_test --version' for details.";
static const char LICENSE[]     = "This program is free software; you can redistribute it and/or modify\n" \
                                  "it under the terms of the GNU General Public License as published by\n" \
                                  "the Free Software Foundation; either version 2 of the License, or\n" \
                                  "(at your option) any later version.\n\n" \
                                  "This program is distributed in the hope that it will be useful,\n" \
                                  "but WITHOUT ANY WARRANTY; without even the implied warranty of\n" \
                                  "MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\n" \
                                  "GNU General Public License for more details.\n\n" \
                                  "You should have received a copy of the GNU General Public License along\n" \
                                  "with this program; if not, see <https://www.gnu.org/licenses/>.\n\n" \
                                  "Note: The libPCBUSB is licensed under a freeware license without any\n" \
                                  "warranty or support.  The libPCBUSB is not part of this program.\n" \
                                  "It can be downloaded from <https://www.mac-can.com/>.";
#endif
#else
static const char APPLICATION[] = "CAN Sender for PEAK-System PCAN Interfaces, Version " VERSION_STRING;
static const char COPYRIGHT[]   = "Copyright (c) 2025-2026 by Uwe Vogt, UV Software, Berlin";
static const char WARRANTY[]    = "This program comes with ABSOLUTELY NO WARRANTY!\n\n" \
                                  "This is free software, and you are welcome to redistribute it\n" \
                                  "under certain conditions; type `can_send --version' for details.";
static const char LICENSE[]     = "This program is free software; you can redistribute it and/or modify\n" \
                                  "it under the terms of the GNU General Public License as published by\n" \
                                  "the Free Software Foundation; either version 2 of the License, or\n" \
                                  "(at your option) any later version.\n\n" \
                                  "This program is distributed in the hope that it will be useful,\n" \
                                  "but WITHOUT ANY WARRANTY; without even the implied warranty of\n" \
                                  "MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\n" \
                                  "GNU General Public License for more details.";
#endif

/*  -----------  includes  -----------------------------------------------
 */
#if (OPTION_PCBUSB_STANDALONE != 0)
#include "pcan_api.h"
#else
#if defined(__APPLE__)
#include "PCBUSB.h"
#else
#include "PCANBasic.h"
#endif
#endif
#include "bitrates.h"
#include "timer.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <unistd.h>
#include <libgen.h>
#include <getopt.h>
#include <signal.h>
#include <errno.h>
#include <time.h>
#include <ctype.h>

#include <sys/time.h>
#include <sys/types.h>

#include <inttypes.h>


/*  -----------  options  ---------------------------------------------------
 */


/*  -----------  defines  ---------------------------------------------------
 */
#define TX_TIMEOUT   TIMER_MSEC(100)

#define FAST_BITRATE(x)  ((x.brp != 0) && (x.tseg1 != 0) && (x.tseg2 != 0) && (x.sjw != 0))

#define CAN_MAX_STD_ID  0x7FFU
#define CAN_MAX_XTD_ID  0x1FFFFFFFU
#define CAN_MAX_DLC     8
#define CAN_MAX_LEN     8
#define CANFD_MAX_DLC   15
#define CANFD_MAX_LEN   64
#ifndef DLC2LEN
#define DLC2LEN(x)  dlc_table[((x) < 16U) ? (x) : 15U]
#endif
#ifndef LEN2DLC
#define LEN2DLC(x)  ((x) > 48U) ? 0xFU : \
                    ((x) > 32U) ? 0xEU : \
                    ((x) > 24U) ? 0xDU : \
                    ((x) > 20U) ? 0xCU : \
                    ((x) > 16U) ? 0xBU : \
                    ((x) > 12U) ? 0xAU : \
                    ((x) > 8U) ?  0x9U : (x)
#endif
#define IS_EOL(c)   (((c) == '\0') || ((c) == '\n') || ((c) == '\r'))
#define IS_HEX(c)   (isdigit(c) || (((c) >= 'A') && ((c) <= 'F')) || (((c) >= 'a') && ((c) <= 'f')))
#define IS_DIGIT(c) (isdigit(c))
#define IS_SPACE(c) (isspace(c))
#define CHR2DEC(c)  ((c) >= '0' && (c) <= '9' ? (c) - '0' : 0xFF)
#define CHR2HEX(c)  ((c) >= '0' && (c) <= '9' ? (c) - '0' : \
                     (c) >= 'a' && (c) <= 'f' ? (c) - 'a' + 10 : \
                     (c) >= 'A' && (c) <= 'F' ? (c) - 'A' + 10 : 0xFF)
#define CANFD_BRS   0x01 /* bit rate switch (second bitrate for payload data) */
#define CANFD_ESI   0x02 /* error state indicator of the transmitting node */
#define CANFD_FDF   0x04 /* mark CAN FD for dual use of struct canfd_frame */


/*  -----------  types  -----------------------------------------------------
 */


/*  -----------  prototypes  ------------------------------------------------
 */
static void sigterm(int signo);
static void usage(FILE *stream, const char *program);
static void version(FILE *stream, const char *program);

static int list_bitrates(BYTE op_mode);
static int list_interfaces(void);
static int test_interfaces(void);

static int parse_msg(const char *str, TPCANMsg *msg, uint32_t *cnt, uint32_t *cyc, int *inc);
static void send_messages(TPCANHandle channel);

static int parse_msg_fd(const char *str, TPCANMsgFD *msg, uint32_t *cnt, uint32_t *cyc, int *inc);
static void send_fd_messages(TPCANHandle channel);


/*  -----------  variables  ----------------------------------------------
 */
static volatile sig_atomic_t running = 1;


/*  - - - - - -  from CAN API Defs - - - - - - - - - - - - - - - - - - - -
 */
#define PCAN_BOARDS     (8)
static struct _can_board_t
{
  unsigned long type;                  /**< board type */
  char* name;                          /**< board name */
} can_board[PCAN_BOARDS] = {
  {PCAN_USBBUS1,                           "PCAN-USB1"},
  {PCAN_USBBUS2,                           "PCAN-USB2"},
  {PCAN_USBBUS3,                           "PCAN-USB3"},
  {PCAN_USBBUS4,                           "PCAN-USB4"},
  {PCAN_USBBUS5,                           "PCAN-USB5"},
  {PCAN_USBBUS6,                           "PCAN-USB6"},
  {PCAN_USBBUS7,                           "PCAN-USB7"},
  {PCAN_USBBUS8,                           "PCAN-USB8"},
};

/*  -----------  main  ---------------------------------------------------
 */
int main(int argc, char *argv[])
{
    TPCANHandle channel = PCAN_USBBUS1;
    TPCANStatus status;
    int opt, i;
    long  board = -1; int b;
    BYTE  op_mode = PCAN_MESSAGE_STANDARD; int op = 0;
    BYTE  trace = PCAN_PARAMETER_OFF; int ts = 0;
    long  baudrate = PCAN_BAUD_250K; int bd = 0;
    int   show_version = 0;
    int   verbose = 0;
    int   num_boards = 0;
    BYTE  buffer[256]; /* char *device, *firmware, *software, *library; */
    DWORD device_id = 8472;
    /* Default Bit-rate */
    TPCANBitrateFD bitrate = "f_clock_mhz=80,nom_brp=1,nom_tseg1=255,nom_tseg2=64,nom_sjw=64,data_brp=2,data_tseg1=14,data_tseg2=5,data_sjw=5";
    long unsigned freq = 0; struct btr_bit_timing slow, fast;

    struct option long_options[] = {
        {"baudrate", required_argument, 0, 'b'},
        {"bitrate", required_argument, 0, 'B'},
        {"verbose", no_argument, 0, 'v'},
        {"mode", required_argument, 0, 'm'},
        {"trace", required_argument, 0, 'Y'},
        {"list-bitrates", optional_argument, 0, 'l'},
        {"list-boards", no_argument, 0, 'L'},
        {"test-boards", no_argument, 0, 'T'},
        {"help", no_argument, 0, 'h'},
        {"version", no_argument, &show_version, 1},
        {0, 0, 0, 0}
    };

    /* signal handler */
    if ((signal(SIGINT, sigterm) == SIG_ERR) ||
#if !defined(_WIN32) && !defined(_WIN64)
       (signal(SIGHUP, sigterm) == SIG_ERR) ||
#endif
       (signal(SIGTERM, sigterm) == SIG_ERR)) {
        perror("+++ error");
        return EXIT_FAILURE;
    }
    /* scan command-line */
    while ((opt = getopt_long(argc, (char * const *)argv, "b:vm:laLTvh", long_options, &i)) != -1) {
        switch (opt) {
        /* option '--baudrate=<baudrate>' (-b) */
        case 'b':
            if (bd++) {
                fprintf(stderr, "%s: duplicated option `--baudrate' (%c)\n", basename(argv[0]), opt);
                return EXIT_FAILURE;
            }
            if (sscanf(optarg, "%li", &baudrate) != 1) {
                fprintf(stderr, "%s: illegal argument for option `--baudrate' (%c)\n", basename(argv[0]), opt);
                return EXIT_FAILURE;
            }
            switch (baudrate) {
                case 0: case 1000: case 1000000: baudrate = PCAN_BAUD_1M; break;
                case 1: case 800:  case 800000:  baudrate = PCAN_BAUD_800K; break;
                case 2: case 500:  case 500000:  baudrate = PCAN_BAUD_500K; break;
                case 3: case 250:  case 250000:  baudrate = PCAN_BAUD_250K; break;
                case 4: case 125:  case 125000:  baudrate = PCAN_BAUD_125K; break;
                case 5: case 100:  case 100000:  baudrate = PCAN_BAUD_100K; break;
                case 6: case 50:   case 50000:   baudrate = PCAN_BAUD_50K; break;
                case 7: case 20:   case 20000:   baudrate = PCAN_BAUD_20K; break;
                case 8: case 10:   case 10000:   baudrate = PCAN_BAUD_10K; break;
                default:
                    fprintf(stderr, "%s: illegal argument for option `--baudrate' (%c)\n", basename(argv[0]), opt);
                    return EXIT_FAILURE;
            }
            bitrate = NULL;
            break;
        /* option '--bitrate=<bit-rate>' as string */
        case 'B':
            if (bd++) {
                fprintf(stderr, "%s: duplicated option `--bitrate'\n", basename(argv[0]));
                return EXIT_FAILURE;
            }
            if (!btr_string_to_bit_timing(optarg, &freq, &slow, &fast)) {
                fprintf(stderr, "%s: illegal argument for option `--bitrate'\n", basename(argv[0]));
                return EXIT_FAILURE;
            }
            bitrate = optarg;
            baudrate = 0;
            break;
        /* option '--verbose' (-v) */
        case 'v':
            if (verbose) {
                fprintf(stderr, "%s: duplicated option `--verbose' (%c)\n", basename(argv[0]), opt);
                return EXIT_FAILURE;
            }
            verbose = 1;
            break;
        /* option '--mode=(2.0|FDF[+BRS])' (-m) */
        case 'm':
            if (op++) {
                fprintf(stderr, "%s: duplicated option `--mode' (%c)\n", basename(argv[0]), opt);
                return EXIT_FAILURE;
            }
            if (!strcasecmp(optarg, "DEFAULT") || !strcasecmp(optarg, "CLASSIC") || !strcasecmp(optarg, "CLASSICAL") ||
                !strcasecmp(optarg, "CAN2.0") || !strcasecmp(optarg, "CAN20") || !strcasecmp(optarg, "2.0") ||
                !strcasecmp(optarg, "CANCC") || !strcasecmp(optarg, "CCF") || !strcasecmp(optarg, "CC"))
                op_mode = PCAN_MESSAGE_STANDARD;
            else if (!strcasecmp(optarg, "CANFD") || !strcasecmp(optarg, "FDF") || !strcasecmp(optarg, "FD"))
                op_mode = PCAN_MESSAGE_FD;
            else if (!strcasecmp(optarg, "CANFD+BRS") || !strcasecmp(optarg, "FDF+BRS") || !strcasecmp(optarg, "FD+BRS"))
                op_mode = PCAN_MESSAGE_FD | PCAN_MESSAGE_BRS;
            else {
                fprintf(stderr, "%s: illegal argument for option `--mode' (%c)\n", basename(argv[0]), opt);
                return EXIT_FAILURE;
            }
            break;
        /* option '--trace=(ON|OFF)' */
        case 'Y':
            if (ts++) {
                fprintf(stderr, "%s: duplicated option `--trace'\n", basename(argv[0]));
                return EXIT_FAILURE;
            }
            if (!strcasecmp(optarg, "OFF") || !strcasecmp(optarg, "NO") || !strcasecmp(optarg, "n") || !strcasecmp(optarg, "0"))
                trace = PCAN_PARAMETER_OFF;
            else if (!strcasecmp(optarg, "ON") || !strcasecmp(optarg, "YES") || !strcasecmp(optarg, "y") || !strcasecmp(optarg, "1"))
                trace = PCAN_PARAMETER_ON;
            else {
                fprintf(stderr, "%s: illegal argument for option `--trace'\n", basename(argv[0]));
                return EXIT_FAILURE;
            }
            break;
        /* option '--list-bitrates[=(2.0|FDF[+BRS])]' */
        case 'l':
            fprintf(stdout, "%s\n%s\n\n%s\n\n", APPLICATION, COPYRIGHT, WARRANTY);
            /* list bit-rates (depending on operation mode) */
            if (optarg != NULL) {
                if (op++) {
                    fprintf(stderr, "%s: option `--list-bitrates' - operation mode already set'\n", basename(argv[0]));
                    return EXIT_FAILURE;
                }
                if (!strcasecmp(optarg, "DEFAULT") || !strcasecmp(optarg, "CLASSIC") || !strcasecmp(optarg, "CLASSICAL") ||
                    !strcasecmp(optarg, "CAN2.0") || !strcasecmp(optarg, "CAN20") || !strcasecmp(optarg, "2.0") ||
                    !strcasecmp(optarg, "CANCC") || !strcasecmp(optarg, "CCF") || !strcasecmp(optarg, "CC"))
                    op_mode = PCAN_MESSAGE_STANDARD;
                else if (!strcasecmp(optarg, "CANFD") || !strcasecmp(optarg, "FDF") || !strcasecmp(optarg, "FD"))
                    op_mode = PCAN_MESSAGE_FD;
                else if (!strcasecmp(optarg, "CANFD+BRS") || !strcasecmp(optarg, "FDF+BRS") || !strcasecmp(optarg, "FD+BRS"))
                    op_mode = PCAN_MESSAGE_FD | PCAN_MESSAGE_BRS;
                else {
                    fprintf(stderr, "%s: illegal argument for option `--list-bitrates'\n", basename(argv[0]));
                    return EXIT_FAILURE;
                }
            }
            (void)list_bitrates(op_mode);
            return EXIT_SUCCESS;
        case 'a':  /* option '--list-boards' (-a, deprecated) */
        case 'L':  /* option '--list-boards' (-L) */
            fprintf(stdout, "%s\n%s\n\n%s\n\n", APPLICATION, COPYRIGHT, WARRANTY);
            /* list all supported interfaces */
            num_boards = list_interfaces();
            fprintf(stdout, "Number of supported CAN interfaces=%i\n", num_boards);
            return (num_boards >= 0) ? EXIT_SUCCESS : EXIT_FAILURE;
        /* option '--test-boards' (-T) */
        case 'T':
            fprintf(stdout, "%s\n%s\n\n%s\n\n", APPLICATION, COPYRIGHT, WARRANTY);
            /* list all available interfaces */
            num_boards = test_interfaces();
            fprintf(stdout, "Number of present CAN interfaces=%i\n", num_boards);
            return (num_boards >= 0) ? EXIT_SUCCESS : EXIT_FAILURE;
        /* option '--help' (-h) */
        case 'h':
            usage(stdout, basename(argv[0]));
            return EXIT_SUCCESS;
        case '?':
            if (!opterr)
                usage(stderr, basename(argv[0]));
            return EXIT_FAILURE;
        default:
            if (show_version) {
                version(stdout, basename(argv[0]));
                return EXIT_SUCCESS;
            }
            else {
                usage(stderr, basename(argv[0]));
                return EXIT_FAILURE;
            }
        }
    }
    /* - check if one and only one <interface> is given */
    if (optind + 1 != argc) {
        if (optind == argc)
            fprintf(stderr, "%s: no interface given\n", basename(argv[0]));
        else
            fprintf(stderr, "%s: too many arguments given\n", basename(argv[0]));
        return EXIT_FAILURE;
    }
    /* - first search the <interface> by its name in the device list */
    for (b = 0; b < PCAN_BOARDS; b++) {
        if (strcasecmp(argv[optind], can_board[b].name) == 0) {
            board = can_board[b].type;
            break;
        }
    }
    /* if not found, search the <interface> by its channel handle in the device list */
    if (b >= PCAN_BOARDS) {
        if (sscanf(argv[optind], "%li", &board) != 1) {
            fprintf(stderr, "%s: illegal argument\n", basename(argv[0]));
            return EXIT_FAILURE;
        }
        for (b = 0; b < PCAN_BOARDS; b++) {
            if (board == (long)can_board[b].type)
                break;
        }
        if (b >= PCAN_BOARDS) {
            fprintf(stderr, "%s: illegal argument\n", basename(argv[0]));
            return EXIT_FAILURE;
        }
    }
    /* - check if a bit-rate string is given for CAN FD mode */
    if ((op_mode & PCAN_MESSAGE_FD) && (bitrate == NULL)) {
        fprintf(stderr, "%s: illegal combination of options `--mode' (m) and `--baudrate' (b)\n", basename(argv[0]));
        return EXIT_FAILURE;
    }
    /* - check is a BTR0BTR1 value is given for CAN 2.0 mode */
    if (!(op_mode & PCAN_MESSAGE_FD) && (baudrate == 0)) {
        fprintf(stderr, "%s: illegal combination of options `--mode' (m) and `--bitrate'\n", basename(argv[0]));
        return EXIT_FAILURE;
    }
    /* CAN Tester for PCAN-USB interfaces */
    fprintf(stdout, "%s\n%s\n\n%s\n\n", APPLICATION, COPYRIGHT, WARRANTY);
    /* - show operation mode and bit-rate settings */
    if (verbose) {
        fprintf(stdout, "Op.-Mode=%s", (op_mode & PCAN_MESSAGE_FD) ? "CANFD" : "CAN2.0");
        if ((op_mode & PCAN_MESSAGE_BRS)) fprintf(stdout, "+BRS");
        fprintf(stdout, " (op_mode=%02Xh)\n", op_mode);
        if ((op_mode & PCAN_MESSAGE_FD)) {
            (void)btr_string_to_bit_timing(bitrate, &freq, &slow, &fast);
            fprintf(stdout, "Bit-rate=%.0fkbps@%.1f%%",
                (float)btr_calc_bit_rate_nominal(&slow, freq) / 1000.,
                (float)btr_calc_sample_point_nominal(&slow) * 100.);
            if ((op_mode & PCAN_MESSAGE_BRS) && FAST_BITRATE(fast))
                fprintf(stdout, ":%.0fkbps@%.1f%%",
                    (float)btr_calc_bit_rate_data(&fast, freq) / 1000.,
                    (float)btr_calc_sample_point_data(&fast) * 100.);
            fprintf(stdout, " (%s)\n\n", bitrate);
        }
        else {
            fprintf(stdout, "Baudrate=%skbps (BTR0BTR1=%04lx)\n\n",
                    baudrate == PCAN_BAUD_1M ? "1000" :
                    baudrate == PCAN_BAUD_800K ?  "800" :
                    baudrate == PCAN_BAUD_500K ?  "500" :
                    baudrate == PCAN_BAUD_250K ?  "250" :
                    baudrate == PCAN_BAUD_125K ?  "125" :
                    baudrate == PCAN_BAUD_100K ?  "100" :
                    baudrate == PCAN_BAUD_50K  ?   "50" :
                    baudrate == PCAN_BAUD_20K  ?   "20" :
                    baudrate == PCAN_BAUD_10K  ?   "10" : "?", baudrate);
        }
    }
    /* - initialization */
    fprintf(stdout, "Hardware=%s...", can_board[b].name);
    fflush (stdout);
    channel = (TPCANHandle)can_board[b].type;
    if (!(op_mode & PCAN_MESSAGE_FD)) {
        if ((status = CAN_Initialize(channel, (TPCANBaudrate)baudrate, PCAN_USB, 0, 0)) != PCAN_ERROR_OK) {
            fprintf(stdout, "FAILED!\n");
            fprintf(stderr, "+++ error: CAN_Initialize PCAN-USB%u returned 0x%X\n", (channel - 0x50), status);
            return EXIT_FAILURE;
        }
        fprintf(stdout, "OK!\nBaudrate=%lukbps...",
            btr_calc_bit_rate_sja1000((unsigned short)baudrate) / 1000);
    }
    else {
        if (!btr_string_to_bit_timing(bitrate, &freq, &slow, &fast)) {
            fprintf(stdout, "FAILED!\n");
            fprintf(stderr, "+++ error: CAN_InitializeFD PCAN-USB%u with wrong bit-rate\n", (channel - 0x50));
            return (int)-1;
        }
        if ((status = CAN_InitializeFD(channel, bitrate)) != PCAN_ERROR_OK) {
            fprintf(stdout, "FAILED!\n");
            fprintf(stderr, "+++ error: CAN_InitializeFD PCAN-USB%u returned 0x%X\n", (channel - 0x50), status);
            return EXIT_FAILURE;
        }
        fprintf(stdout, "OK!\nBit-rate=%.0fkbps",
            (float)btr_calc_bit_rate_nominal(&slow, freq) / 1000.);
        if ((op_mode & PCAN_MESSAGE_BRS) && FAST_BITRATE(fast))
            fprintf(stdout, ":%.0fkbps",
                (float)btr_calc_bit_rate_data(&fast, freq) / 1000.);
        fprintf(stdout, "...");
    }
    if (trace != PCAN_PARAMETER_OFF) {
        if (getcwd((char*)buffer, 256) == NULL) {
            fprintf(stdout, "FAILED!\n");
            perror("+++ error");
            (void)CAN_Uninitialize(channel);
            return EXIT_FAILURE;
        }
        if ((status = CAN_SetValue(channel, PCAN_TRACE_LOCATION, (void*)buffer, 256U)) != PCAN_ERROR_OK) {
            fprintf(stdout, "FAILED!\n");
            fprintf(stderr, "+++ error: CAN_SetValue PCAN-USB%u (PCAN_TRACE_LOCATION=%s) returned 0x%X\n", (channel - 0x50), (char*)buffer, status);
            (void)CAN_Uninitialize(channel);
            return EXIT_FAILURE;
        }
        buffer[0] = TRACE_FILE_SINGLE | TRACE_FILE_DATE | TRACE_FILE_TIME | TRACE_FILE_OVERWRITE;
        if ((status = CAN_SetValue(channel, PCAN_TRACE_CONFIGURE, (void*)&buffer[0], sizeof(BYTE))) != PCAN_ERROR_OK) {
            fprintf(stdout, "FAILED!\n");
            fprintf(stderr, "+++ error: CAN_SetValue PCAN-USB%u (PCAN_TRACE_CONFIGURE=%X) returned 0x%X\n", (channel - 0x50), buffer[0], status);
            (void)CAN_Uninitialize(channel);
            return EXIT_FAILURE;
        }
        if ((status = CAN_SetValue(channel, PCAN_TRACE_STATUS, (void*)&trace, sizeof(trace))) != PCAN_ERROR_OK) {
            fprintf(stdout, "FAILED!\n");
            fprintf(stderr, "+++ error: CAN_SetValue PCAN-USB%u (PCAN_TRACE_STATUS=%X) returned 0x%X\n", (channel - 0x50), trace, status);
            (void)CAN_Uninitialize(channel);
            return EXIT_FAILURE;
        }
    }
    fprintf(stdout, "OK!\n");
    /* - do your job well: */
    if (!(op_mode & PCAN_MESSAGE_FD))
        send_messages(channel);
    else
        send_fd_messages(channel);
    /* - teardown */
    if (CAN_GetValue(channel, PCAN_HARDWARE_NAME, buffer, 256) == PCAN_ERROR_OK) {
        fprintf(stdout, "Hardware: %s", buffer);
        if (CAN_GetValue(channel, PCAN_DEVICE_ID, (void*)&device_id, sizeof(DWORD)) == PCAN_ERROR_OK)
            fprintf(stdout, " (DeviceId=0x%02"PRIx32")", device_id);
        fprintf(stdout, "\n");
    }
    if (CAN_GetValue(channel, PCAN_CHANNEL_VERSION, buffer, 256) == PCAN_ERROR_OK) {
        fprintf(stdout, "Firmware: %s\n", buffer);
    }
    if (CAN_GetValue(channel, PCAN_API_VERSION, buffer, 256) == PCAN_ERROR_OK) {
        fprintf(stdout, "Software: API Version %s\n", buffer);
    }
    if ((status = CAN_Uninitialize(channel)) != PCAN_ERROR_OK) {
        fprintf(stderr, "+++ error: CAN_Uninitialize PCAN-USB%u returned 0x%X\n", (channel - 0x50), status);
        return EXIT_FAILURE;
    }
    fprintf(stdout, "%s\n", COPYRIGHT);
    return EXIT_SUCCESS;
}

/*  -----------  local functions  ----------------------------------------
 */
static int list_interfaces(void)
{
    int i;

    fprintf(stdout, "Supported hardware:\n");
    for (i = 0; i < PCAN_BOARDS; i++) {
        fprintf(stdout, "\"%s\" (VendorName=\"PEAK-System\", LibraryId=400, BoardType=%lxh)\n", can_board[i].name, can_board[i].type);
    }
    return i;
}

static int test_interfaces(void)
{
    TPCANStatus status;
    int i, n = 0;
    BYTE test;
    DWORD device_id;

    for (i = 0; i < PCAN_BOARDS; i++) {
        if ((status = CAN_GetValue(PCAN_USBBUS1+i, PCAN_CHANNEL_CONDITION, &test, sizeof(BYTE))) == PCAN_ERROR_OK) {
            if (test > PCAN_CHANNEL_UNAVAILABLE) {
                fprintf(stdout, "Hardware=%s...", can_board[i].name);
                fflush(stdout);
                timer_delay(TIMER_MSEC(333));
                fprintf(stdout, "%s", (test >= PCAN_CHANNEL_OCCUPIED) ? "occupied" : "available");
                if (CAN_GetValue(PCAN_USBBUS1+i, PCAN_DEVICE_ID, (void*)&device_id, sizeof(DWORD)) == PCAN_ERROR_OK)
                    fprintf(stdout, " (DeviceId=0x%02"PRIx32")", device_id);
                fprintf(stdout, "\n");
                n++;
            }
        }
        else {
            fprintf(stderr, "+++ error: CAN_GetStatus PCAN_CHANNEL_CONDITION of PCAN-USB%i returned 0x%X\n", i+1, status);
            return (-1);
        }
    }
    if (n == 0) {
        fprintf(stdout, "No hardware found!\n");
    }
    return n;
}

static int list_bitrates(BYTE op_mode)
{
    if (op_mode & PCAN_MESSAGE_FD) {
        if (op_mode & PCAN_MESSAGE_BRS) {
            fprintf(stdout, "Bitrates - CAN FD with Bit-rate Switching (BRS):\n");
            fprintf(stdout, "  1000kbps@80.0%%:8000kbps@60.0%%=\"f_clock_mhz=80,nom_brp=1,nom_tseg1=63,nom_tseg2=16,nom_sjw=16,data_brp=1,data_tseg1=5,data_tseg2=4,data_sjw=4\"\n");
            fprintf(stdout, "  1000kbps@80.0%%:5000kbps@62.5%%=\"f_clock_mhz=80,nom_brp=1,nom_tseg1=63,nom_tseg2=16,nom_sjw=16,data_brp=1,data_tseg1=9,data_tseg2=6,data_sjw=6\"\n");
            fprintf(stdout, "   500kbps@80.0%%:4000kbps@70.0%%=\"f_clock_mhz=80,nom_brp=1,nom_tseg1=127,nom_tseg2=32,nom_sjw=32,data_brp=1,data_tseg1=13,data_tseg2=6,data_sjw=6\"\n");
            fprintf(stdout, "   500kbps@80.0%%:2000kbps@75.0%%=\"f_clock_mhz=80,nom_brp=1,nom_tseg1=127,nom_tseg2=32,nom_sjw=32,data_brp=2,data_tseg1=14,data_tseg2=5,data_sjw=5\"\n");
            fprintf(stdout, "   250kbps@80.0%%:2000kbps@75.0%%=\"f_clock_mhz=80,nom_brp=1,nom_tseg1=255,nom_tseg2=64,nom_sjw=64,data_brp=2,data_tseg1=14,data_tseg2=5,data_sjw=5\"\n");
            fprintf(stdout, "   250kbps@80.0%%:1000kbps@80.0%%=\"f_clock_mhz=80,nom_brp=1,nom_tseg1=255,nom_tseg2=64,nom_sjw=64,data_brp=4,data_tseg1=15,data_tseg2=4,data_sjw=4\"\n");
            fprintf(stdout, "   125kbps@80.0%%:1000kbps@80.0%%=\"f_clock_mhz=80,nom_brp=2,nom_tseg1=255,nom_tseg2=64,nom_sjw=64,data_brp=4,data_tseg1=15,data_tseg2=4,data_sjw=4\"\n");
            return 4;
        }
        else {
            fprintf(stdout, "Bitrates - CAN FD without Bit-rate Switching (BRS):\n");
            fprintf(stdout, "  1000kbps@80.0%%=\"f_clock_mhz=80,nom_brp=1,nom_tseg1=63,nom_tseg2=16,nom_sjw=16\"\n");
            fprintf(stdout, "   500kbps@80.0%%=\"f_clock_mhz=80,nom_brp=1,nom_tseg1=127,nom_tseg2=32,nom_sjw=32\"\n");
            fprintf(stdout, "   250kbps@80.0%%=\"f_clock_mhz=80,nom_brp=1,nom_tseg1=255,nom_tseg2=64,nom_sjw=64\"\n");
            fprintf(stdout, "   125kbps@80.0%%=\"f_clock_mhz=80,nom_brp=2,nom_tseg1=255,nom_tseg2=64,nom_sjw=64\"\n");
            return 4;
        }
    }
    else {
        fprintf(stdout, "Bitrates - CAN Classic (SJA1000 bit-timing register):\n");
        fprintf(stdout, "  1000kbps@75.0%%=\"BTR0BTR1=0x%04x\"\n", PCAN_BAUD_1M);
        fprintf(stdout, "   800kbps@80.0%%=\"BTR0BTR1=0x%04x\"\n", PCAN_BAUD_800K);
        fprintf(stdout, "   500kbps@87.5%%=\"BTR0BTR1=0x%04x\"\n", PCAN_BAUD_500K);
        fprintf(stdout, "   250kbps@87.5%%=\"BTR0BTR1=0x%04x\"\n", PCAN_BAUD_250K);
        fprintf(stdout, "   125kbps@87.5%%=\"BTR0BTR1=0x%04x\"\n", PCAN_BAUD_125K);
        fprintf(stdout, "   100kbps@85.0%%=\"BTR0BTR1=0x%04x\"\n", PCAN_BAUD_100K);
        fprintf(stdout, "    50kbps@85.0%%=\"BTR0BTR1=0x%04x\"\n", PCAN_BAUD_50K);
        fprintf(stdout, "    20kbps@85.0%%=\"BTR0BTR1=0x%04x\"\n", PCAN_BAUD_20K);
        fprintf(stdout, "    10kbps@85.0%%=\"BTR0BTR1=0x%04x\"\n", PCAN_BAUD_10K);
        fprintf(stdout, "     5kbps@68.0%%=\"BTR0BTR1=0x%04x\"\n", PCAN_BAUD_5K);
        return 10;
    }
}

static void send_messages(TPCANHandle channel) {
    TPCANMsg message = {};
    TPCANStatus status;
    char string[1024];
    uint32_t count = 0;
    uint32_t cycle = 0;
    int incr = 0;

    // struct timespec t0;
    // uint64_t dt = 0;
    uint32_t data = 0;
#if !defined(_WIN32) && !defined(_WIN64)
    fprintf(stdout, "\nEnter a message to send (or ^D to quit):\n");
#else
	fprintf(stdout, "\nEnter a message to send (or ^Z + Enter to quit):\n");
#endif
    while (!feof(stdin) && running) {
        fprintf(stdout, "> "); fflush(stdout);
        memset(&message, 0, sizeof(message));
        string[0] = '\0';
        // read a string from stdin
        if (fgets(string, sizeof(string), stdin) == NULL) {
            break;
        }
        if (string[0] == '\n') {
            continue;
        }
        // parse message from string
        if (parse_msg(string, &message, &count, &cycle, &incr) < 0) {
            fprintf(stderr, "! Sorry, you entered an invalid message (syntax error)\n");
            continue;
        }
        // send message one or more times
        for (uint32_t i = 0; (i < count) && running; i++) {
            // // t0 timestamp - start of journey
            // t0 = CTimer::GetTime();
            (void)timer_restart(TIMER_GPT0, TX_TIMEOUT);
            // send message, retry when busy
            do {
                status = CAN_Write(channel, &message);
            } while (((status & ~PCAN_ERROR_ANYBUSERR) == PCAN_ERROR_QXMTFULL) && !timer_timeout(TIMER_GPT0) && running);
            // abort on error
            if ((status & ~PCAN_ERROR_ANYBUSERR)  != PCAN_ERROR_OK) {
                fprintf(stderr, "! Sorry, the message could not be sent (error=%i)\n", status);
                break;
            }
            if ((status & PCAN_ERROR_ANYBUSERR) != 0) {
                fprintf(stderr, "! Warning: the message was sent with a bus error (error=%i)\n", status);
            }
            // // t1 timestamp - end of journey
            // dt = CTimer::DiffTimeInUsec(t0, CTimer::GetTime());
            // // delay if t1-t0 < cycle time
            // if ((0 < cycle) && (dt < cycle)) {
            //     CTimer::Delay(cycle - dt);
            // }
            (void)timer_delay(TIMER_USEC(cycle));
            // increment or decrement data
            data = (uint32_t)message.DATA[0]
                 | ((uint32_t)message.DATA[1] << 8)
                 | ((uint32_t)message.DATA[2] << 16)
                 | ((uint32_t)message.DATA[3] << 24);
            if (incr > 0) {
                data++;
            } else if (incr < 0) {
                data--;
            }
            // up- or down-counting number
            message.DATA[0] = (uint8_t)(data & 0xFF);
            message.DATA[1] = (uint8_t)((data >> 8) & 0xFF);
            message.DATA[2] = (uint8_t)((data >> 16) & 0xFF);
            message.DATA[3] = (uint8_t)((data >> 24) & 0xFF);
        }
    }
    fprintf(stdout, "\n");
}

static void send_fd_messages(TPCANHandle channel) {
    TPCANMsgFD message = {};
    TPCANStatus status;
    char string[1024];
    uint32_t count = 0;
    uint32_t cycle = 0;
    int incr = 0;

    // struct timespec t0;
    // uint64_t dt = 0;
    uint32_t data = 0;
#if !defined(_WIN32) && !defined(_WIN64)
    fprintf(stdout, "\nEnter a message to send (or ^D to quit):\n");
#else
	fprintf(stdout, "\nEnter a message to send (or ^Z + Enter to quit):\n");
#endif
    while (!feof(stdin) && running) {
        fprintf(stdout, "> "); fflush(stdout);
        memset(&message, 0, sizeof(message));
        string[0] = '\0';
        // read a string from stdin
        if (fgets(string, sizeof(string), stdin) == NULL) {
            break;
        }
        if (string[0] == '\n') {
            continue;
        }
        // parse message from string
        if (parse_msg_fd(string, &message, &count, &cycle, &incr) < 0) {
            fprintf(stderr, "! Sorry, you entered an invalid message (syntax error)\n");
            continue;
        }
        // send message one or more times
        for (uint32_t i = 0; (i < count) && running; i++) {
            // // t0 timestamp - start of journey
            // t0 = CTimer::GetTime();
            (void)timer_restart(TIMER_GPT0, TX_TIMEOUT);
            // send message, retry when busy
            do {
                status = CAN_WriteFD(channel, &message);
            } while (((status & ~PCAN_ERROR_ANYBUSERR) == PCAN_ERROR_QXMTFULL) && !timer_timeout(TIMER_GPT0) && running);
            // abort on error
            if ((status & ~PCAN_ERROR_ANYBUSERR) != PCAN_ERROR_OK) {
                fprintf(stderr, "! Sorry, the message could not be sent (error=%i)\n", status);
                break;
            }
            if ((status & PCAN_ERROR_ANYBUSERR) != 0) {
                fprintf(stderr, "! Warning: the message was sent with a bus error (error=%i)\n", status);
            }
            // // t1 timestamp - end of journey
            // dt = CTimer::DiffTimeInUsec(t0, CTimer::GetTime());
            // // delay if t1-t0 < cycle time
            // if ((0 < cycle) && (dt < cycle)) {
            //     CTimer::Delay(cycle - dt);
            // }
            (void)timer_delay(TIMER_USEC(cycle));
            // increment or decrement data
            data = (uint32_t)message.DATA[0]
                 | ((uint32_t)message.DATA[1] << 8)
                 | ((uint32_t)message.DATA[2] << 16)
                 | ((uint32_t)message.DATA[3] << 24);
            if (incr > 0) {
                data++;
            } else if (incr < 0) {
                data--;
            }
            // up- or down-counting number
            message.DATA[0] = (uint8_t)(data & 0xFF);
            message.DATA[1] = (uint8_t)((data >> 8) & 0xFF);
            message.DATA[2] = (uint8_t)((data >> 16) & 0xFF);
            message.DATA[3] = (uint8_t)((data >> 24) & 0xFF);
        }
    }
    fprintf(stdout, "\n");
}

/* parser: SocketCAN ASCII format (see 'can_utils/cansend') */
static int parse_msg(const char *str, TPCANMsg *msg, uint32_t *cnt, uint32_t *cyc, int *inc) {
    unsigned long can_id = 0x000U;
    const char *ptr = str;
    char *endptr;
    
    /* sanity check */
    if (!str || !msg || !cnt || !cyc || !inc) {
        return -1;
    }

    /* initial values */
    memset(msg, 0, sizeof(TPCANMsg));
    *cnt = 1;
    *cyc = 0;
    *inc = 0;

    /* parse CAN identifier */
    can_id = strtoul(ptr, &endptr, 16);
    if ((endptr == ptr) || (((endptr - ptr) != 3) && ((endptr - ptr) != 8))) {
        return -1;
    }
    if ((endptr - ptr) == 8) {
        msg->MSGTYPE |= PCAN_MESSAGE_EXTENDED;
    }
    if ((DWORD)can_id > (DWORD)(msg->MSGTYPE & PCAN_MESSAGE_EXTENDED ? CAN_MAX_XTD_ID : CAN_MAX_STD_ID)) {
        return -1;
    }
    msg->ID = (DWORD)can_id;
    ptr = endptr;

    /* parse frame type */
    if (*ptr != '#') {
        return -1;
    }
    ptr++;

    /* parse data or remote frame */
    if (*ptr == 'R') {
        msg->MSGTYPE |= PCAN_MESSAGE_RTR;
        ptr++;
        /* parse optional DLC */
        if (IS_DIGIT(*ptr)) {
            msg->LEN = (uint8_t)CHR2DEC(*ptr);
            if (msg->LEN > CAN_MAX_DLC) return -1;
            ptr++;
        }
    } else {
        uint8_t len = 0;
        /* parse data (max. 8 bytes resp. 64 bytes for CAN FD) */
        while (!IS_EOL(*ptr) && IS_HEX(*ptr)) {
            if (len >= ((msg->MSGTYPE & PCAN_MESSAGE_FD) ? CANFD_MAX_LEN : CAN_MAX_LEN)) return -1;
            if (!IS_HEX(*(ptr + 1))) return -1; // Ensure there are two hex digits
            char hex_byte[3] = { *ptr, *(ptr + 1), '\0' }; // Create a string with two hex digits
            msg->DATA[len++] = (uint8_t)strtol(hex_byte, NULL, 16);
            ptr += 2; // Move to the next pair of hex digits
            if (*ptr == '.') ptr++; // Skip the '.' separator
        }
        if (*ptr == '.') return -1;
        /* convert data length to DLC */
        msg->LEN = (uint8_t)LEN2DLC(len);
    }

    /* parse optional DLC ('9' .. 'F') */
    if (!(msg->MSGTYPE & PCAN_MESSAGE_FD) && (*ptr == '_')) {
        ptr++;
        if (!IS_HEX(*ptr)) return -1;
        if (CHR2DEC(*ptr) <= CAN_MAX_DLC) return -1;
        /* ignore extra DLC */
        ptr++;
    }

    /* parse optional transmission options */
    if ((*ptr == 'x') || (*ptr == 'X') || (*ptr == '*')) {
        ptr++;
        /* number of messages to send */
        if (!IS_DIGIT(*ptr)) return -1;
        long count = strtoul(ptr, &endptr, 10);
        if ((endptr == ptr) || (count <= 0) || (count > UINT32_MAX)) return -1;
        *cnt = (uint32_t)count;
        ptr = endptr;
        /* cycle time (in [ms]) */
        if ((*ptr == 'C') || (*ptr == 'c')) {
            ptr++;
            if (!IS_DIGIT(*ptr)) return -1;
            long msec = strtoul(ptr, &endptr, 10);
            if ((endptr == ptr) || (msec < 0L) || (msec > 60000L)) return -1;
            *cyc = (uint32_t)(msec * 1000);
            ptr = endptr;
        }
        /* cycle time (in [us]) */
        else if ((*ptr == 'U') || (*ptr == 'u')) {
            ptr++;
            if (!IS_DIGIT(*ptr)) return -1;
            long usec = strtoul(ptr, &endptr, 10);
            if ((endptr == ptr) || (usec < 0L) || (usec > 60000000L)) return -1;
            *cyc = (uint32_t)usec;
            ptr = endptr;
        }
        /* upcounting data */
        if (*ptr == '+') {
            if (*(ptr + 1) == '+') {
                *inc = 1;
                ptr += 2;
            } else {
                return -1;
            }
        }
        /* downcounting data */ 
        else if (*ptr == '-') {
            if (*(ptr + 1) == '-') {
                *inc = -1;
                ptr += 2;
            } else {
                return -1;
            }
        }
    }
    /* check end of string */
    while (IS_SPACE(*ptr)) {
        ptr++;
    }
    if (!IS_EOL(*ptr)) {
        return -1;
    }
    return 0;
}

static int parse_msg_fd(const char *str, TPCANMsgFD *msg, uint32_t *cnt, uint32_t *cyc, int *inc) {
    unsigned long can_id = 0x000U;
    const char *ptr = str;
    char *endptr;

    /* sanity check */
    if (!str || !msg || !cnt || !cyc || !inc) {
        return -1;
    }

    /* initial values */
    memset(msg, 0, sizeof(TPCANMsgFD));
    *cnt = 1;
    *cyc = 0;
    *inc = 0;

    /* parse CAN identifier */
    can_id = strtoul(ptr, &endptr, 16);
    if ((endptr == ptr) || (((endptr - ptr) != 3) && ((endptr - ptr) != 8))) {
        return -1;
    }
    if ((endptr - ptr) == 8) {
        msg->MSGTYPE |= PCAN_MESSAGE_EXTENDED;
    }
    if ((DWORD)can_id > (DWORD)(msg->MSGTYPE & PCAN_MESSAGE_EXTENDED ? CAN_MAX_XTD_ID : CAN_MAX_STD_ID)) {
        return -1;
    }
    msg->ID = (DWORD)can_id;
    ptr = endptr;

    /* parse frame type */
    if (*ptr != '#') {
        return -1;
    }
    ptr++;

    /* parse CAN FD flags if present */
    if (*ptr == '#') {
        ptr++;
        if (!IS_HEX(*ptr)) {
            return -1;
        }
        /* map CAN FD flags */
        char flags = CHR2HEX(*ptr);
        if ((flags < CANFD_FDF) || (flags > (CANFD_FDF | CANFD_BRS | CANFD_ESI))) {
            return -1;
        }
        msg->MSGTYPE |= (flags & CANFD_FDF) ? PCAN_MESSAGE_FD : 0;
        msg->MSGTYPE |= (flags & CANFD_BRS) ? PCAN_MESSAGE_BRS : 0;
        msg->MSGTYPE |= (flags & CANFD_ESI) ? PCAN_MESSAGE_ESI : 0;
        ptr++;
        /* not sure if this is also in linux/can_utils */
        if (*ptr == '.') ptr++;
    }

    /* parse data or remote frame */
    if (*ptr == 'R') {
        msg->MSGTYPE |= PCAN_MESSAGE_RTR;
        ptr++;
        /* parse optional DLC */
        if (IS_DIGIT(*ptr)) {
            msg->DLC = (uint8_t)CHR2DEC(*ptr);
            if (msg->DLC > CAN_MAX_DLC) return -1;
            ptr++;
        }
    } else {
        uint8_t len = 0;
        /* parse data (max. 8 bytes resp. 64 bytes for CAN FD) */
        while (!IS_EOL(*ptr) && IS_HEX(*ptr)) {
            if (len >= ((msg->MSGTYPE & PCAN_MESSAGE_FD) ? CANFD_MAX_LEN : CAN_MAX_LEN)) return -1;
            if (!IS_HEX(*(ptr + 1))) return -1; // Ensure there are two hex digits
            char hex_byte[3] = { *ptr, *(ptr + 1), '\0' }; // Create a string with two hex digits
            msg->DATA[len++] = (uint8_t)strtol(hex_byte, NULL, 16);
            ptr += 2; // Move to the next pair of hex digits
            if (*ptr == '.') ptr++; // Skip the '.' separator
        }
        if (*ptr == '.') return -1;
        /* convert data length to DLC */
        msg->DLC = (uint8_t)LEN2DLC(len);
    }

    /* parse optional DLC ('9' .. 'F') */
    if (!(msg->MSGTYPE & PCAN_MESSAGE_FD) && (*ptr == '_')) {
        ptr++;
        if (!IS_HEX(*ptr)) return -1;
        if (CHR2DEC(*ptr) <= CAN_MAX_DLC) return -1;
        /* ignore extra DLC */
        ptr++;
    }

    /* parse optional transmission options */
    if ((*ptr == 'x') || (*ptr == 'X') || (*ptr == '*')) {
        ptr++;
        /* number of messages to send */
        if (!IS_DIGIT(*ptr)) return -1;
        long count = strtoul(ptr, &endptr, 10);
        if ((endptr == ptr) || (count <= 0) || (count > UINT32_MAX)) return -1;
        *cnt = (uint32_t)count;
        ptr = endptr;
        /* cycle time (in [ms]) */
        if ((*ptr == 'C') || (*ptr == 'c')) {
            ptr++;
            if (!IS_DIGIT(*ptr)) return -1;
            long msec = strtoul(ptr, &endptr, 10);
            if ((endptr == ptr) || (msec < 0L) || (msec > 60000L)) return -1;
            *cyc = (uint32_t)(msec * 1000);
            ptr = endptr;
        }
        /* cycle time (in [us]) */
        else if ((*ptr == 'U') || (*ptr == 'u')) {
            ptr++;
            if (!IS_DIGIT(*ptr)) return -1;
            long usec = strtoul(ptr, &endptr, 10);
            if ((endptr == ptr) || (usec < 0L) || (usec > 60000000L)) return -1;
            *cyc = (uint32_t)usec;
            ptr = endptr;
        }
        /* upcounting data */
        if (*ptr == '+') {
            if (*(ptr + 1) == '+') {
                *inc = 1;
                ptr += 2;
            } else {
                return -1;
            }
        }
        /* downcounting data */ 
        else if (*ptr == '-') {
            if (*(ptr + 1) == '-') {
                *inc = -1;
                ptr += 2;
            } else {
                return -1;
            }
        }
    }
    /* check end of string */
    while (IS_SPACE(*ptr)) {
        ptr++;
    }
    if (!IS_EOL(*ptr)) {
        return -1;
    }
    return 0;
}

static void sigterm(int signo)
{
    //fprintf(stderr, "%s: got signal %d\n", __FILE__, signo);
    running = 0;
    (void)signo;
}

static void usage(FILE *stream, const char *program)
{
    fprintf(stdout, "%s\n%s\n\n%s\n\n", APPLICATION, COPYRIGHT, WARRANTY);
    fprintf(stream, "Usage: %s <interface> [<option>...]\n", program);
    fprintf(stream, "Options:\n");
    fprintf(stream, " -m, --mode=(CCF|FDF[+BRS])    CAN operation mode: CAN CC or CAN FD\n");
    fprintf(stream, " -b, --baudrate=<baudrate>     CAN bit-timing in kbps (default=250)\n");
    fprintf(stream, "     --bitrate=<bit-rate>      CAN bit-rate settings (as key/value list)\n");
    fprintf(stream, " -v, --verbose                 show detailed bit-rate settings\n");
    fprintf(stream, "     --list-bitrates[=<mode>]  list standard bit-rate settings and exit\n");
    fprintf(stream, " -L, --list-boards             list all supported CAN interfaces and exit\n");
    fprintf(stream, " -T, --test-boards             list all available CAN interfaces and exit\n");
    fprintf(stream, " -h, --help                    display this help screen and exit\n");
    fprintf(stream, "     --version                 show version information and exit\n");
#if (0)
    {
        fprintf(stream, "Arguments:\n");
        fprintf(stream, "  <id>           CAN identifier (11-bit or 29-bit)\n");
        fprintf(stream, "  <interface>    CAN interface board (list all with /LIST)\n");
        fprintf(stream, "  <baudrate>     CAN baud rate index (default=3):\n");
        fprintf(stream, "                 0 = 1000 kbps\n");
        fprintf(stream, "                 1 = 800 kbps\n");
        fprintf(stream, "                 2 = 500 kbps\n");
        fprintf(stream, "                 3 = 250 kbps\n");
        fprintf(stream, "                 4 = 125 kbps\n");
        fprintf(stream, "                 5 = 100 kbps\n");
        fprintf(stream, "                 6 = 50 kbps\n");
        fprintf(stream, "                 7 = 20 kbps\n");
        fprintf(stream, "                 8 = 10 kbps\n");
        fprintf(stream, "  <bitrate>      comma-separated key/value list:\n");
        fprintf(stream, "                 f_clock=<value>      frequency in Hz or\n");
        fprintf(stream, "                 f_clock_mhz=<value>  frequency in MHz\n");
        fprintf(stream, "                 nom_brp=<value>      bit-rate prescaler (nominal)\n");
        fprintf(stream, "                 nom_tseg1=<value>    time segment 1 (nominal)\n");
        fprintf(stream, "                 nom_tseg2=<value>    time segment 2 (nominal)\n");
        fprintf(stream, "                 nom_sjw=<value>      sync. jump width (nominal)\n");
        fprintf(stream, "                 nom_sam=<value>      sampling (only SJA1000)\n");
        fprintf(stream, "                 data_brp=<value>     bit-rate prescaler (FD data)\n");
        fprintf(stream, "                 data_tseg1=<value>   time segment 1 (FD data)\n");
        fprintf(stream, "                 data_tseg2=<value>   time segment 2 (FD data)\n");
        fprintf(stream, "                 data_sjw=<value>     sync. jump width (FD data).\n");
    }
#endif
    fprintf(stream, "Syntax:\n");
    fprintf(stream, " <can_frame>:\n");
    fprintf(stream, "  <can_id>#{data}          for CAN CC data frames\n");
    fprintf(stream, "  <can_id>#R{len}          for CAN CC remote frames\n");
    //fprintf(stream, "  <can_id>#{data}_{dlc}    for CAN CC data frames with 9..F DLC\n");
    //fprintf(stream, "  <can_id>#R{len}_{dlc}    for CAN CC remote frames with 9..F DLC\n");
    fprintf(stream, "  <can_id>##<flags>{data}  for CAN FD data frames (up to 64 bytes)\n");
    fprintf(stream, " <can_id>:\n");
    fprintf(stream, "  3  ASCII hex-chars (0 .. F) for Standard frame format (SFF) or\n");
    fprintf(stream, "  8  ASCII hex-chars (0 .. F) for eXtended frame format (EFF)\n");
    fprintf(stream, " {data}:\n");
    fprintf(stream, "  0 .. 8   ASCII hex-values in CAN CC mode (optionally separated by '.') or\n");
    fprintf(stream, "  0 .. 64  ASCII hex-values in CAN FD mode (optionally separated by '.')\n");
    fprintf(stream, " {len}:\n");
    fprintf(stream, "  an optional 0 .. 8 value as RTR frames can contain a valid DLC field\n");
    //fprintf(stream, " _{dlc}:\n");
    //fprintf(stream, "  an optional 9..F data length code value when payload length is 8\n");
    fprintf(stream, " <flags>:\n");
    fprintf(stream, "  one ASCII hex-char (0 .. F) which defines CAN FD flags:\n");
    fprintf(stream, "    4 = FDF               for CAN FD frame format\n");
    fprintf(stream, "    5 = FDF and BRS       for CAN FD with Bit Rate Switch\n");
    fprintf(stream, "    6 = FDF and ESI       for CAN FD with Error State Indicator\n");
    fprintf(stream, "    7 = FDF, BRS and ESI  all together now\n");
    fprintf(stream, "Hazard note:\n");
    fprintf(stream, "  If you connect your CAN device to a real CAN network when using this program,\n");
    fprintf(stream, "  you might damage your application.\n");
}

static void version(FILE *stream, const char *program)
{
    fprintf(stdout, "%s\n%s\n\n%s\n\n", APPLICATION, COPYRIGHT, LICENSE);
    (void)program;
    fprintf(stream, "Written by Uwe Vogt, UV Software, Berlin <https://www.mac-can.com/>\n");
}

/*  ----------------------------------------------------------------------
 *  Uwe Vogt,  UV Software,  Chausseestrasse 33 A,  10115 Berlin,  Germany
 *  Tel.: +49-30-46799872,  Fax: +49-30-46799873,  Mobile: +49-170-3801903
 *  E-Mail: uwe.vogt@uv-software.de,  Homepage: http://www.uv-software.de/
 */
