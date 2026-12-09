#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <libusb.h>

static int send_cmd(libusb_device_handle *h, const uint8_t *tx, int tx_len, uint8_t *rx, int rx_max, int timeout_ms) {
    int actual = 0;
    int r = libusb_bulk_transfer(h, 0x01, (unsigned char *)tx, tx_len, &actual, timeout_ms);
    if (r != 0) {
        fprintf(stderr, "bulk write err: %d (%s), actual=%d\n", r, libusb_error_name(r), actual);
        return -1;
    }
    int rx_actual = 0;
    r = libusb_bulk_transfer(h, 0x81, rx, rx_max, &rx_actual, timeout_ms);
    if (r != 0) {
        fprintf(stderr, "bulk read err: %d (%s), actual=%d\n", r, libusb_error_name(r), rx_actual);
        return -1;
    }
    return rx_actual;
}

static int flash_part(libusb_device_handle *h, const char *dll_path, long offset, size_t size, const char *label) {
    FILE *f = fopen(dll_path, "rb");
    if (!f) { perror("fopen"); return -1; }
    if (fseek(f, offset, SEEK_SET) != 0) { perror("fseek"); fclose(f); return -1; }

    uint8_t *buf = malloc(1 + size);
    if (!buf) { fprintf(stderr, "oom\n"); fclose(f); return -1; }
    buf[0] = 0x7d; /* VCSFW_CMD_BOOTLDR_PATCH */
    if (fread(buf + 1, 1, size, f) != size) {
        fprintf(stderr, "short read\n");
        free(buf); fclose(f); return -1;
    }
    fclose(f);

    printf("Sending %s (%zu bytes)...\n", label, 1 + size);
    uint8_t rx[64] = {0};
    int rx_len = send_cmd(h, buf, (int)(1 + size), rx, sizeof(rx), 20000);
    free(buf);
    if (rx_len < 2) {
        fprintf(stderr, "%s failed: rx_len=%d\n", label, rx_len);
        return -1;
    }
    uint16_t status = (uint16_t)rx[0] | ((uint16_t)rx[1] << 8);
    printf("%s reply (%d bytes): status=0x%04x (%u)\n", label, rx_len, status, status);
    return status == 0 ? 0 : -1;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <path/to/synaWudfBioUsb125.dll>\n", argv[0]);
        return 1;
    }
    const char *dll = argv[1];

    libusb_context *ctx = NULL;
    if (libusb_init(&ctx) != 0) return 1;

    libusb_device_handle *h = libusb_open_device_with_vid_pid(ctx, 0x06cb, 0x00d4);
    if (!h) { fprintf(stderr, "06cb:00d4 not found\n"); return 1; }

    if (libusb_claim_interface(h, 0) != 0) {
        fprintf(stderr, "claim_interface failed\n");
        libusb_close(h);
        return 1;
    }

    uint8_t cmd_ver = 0x01;
    uint8_t rx[64] = {0};
    int rlen = send_cmd(h, &cmd_ver, 1, rx, sizeof(rx), 5000);
    if (rlen < 14) { fprintf(stderr, "GET_VERSION failed (%d)\n", rlen); return 1; }
    printf("Before: fw=%u.%u product=0x%02x\n", rx[10], rx[11], rx[13]);

    if (flash_part(h, dll, 891240, 255588, "MFW_PART1") == 0) {
        if (flash_part(h, dll, 1146832, 195428, "MFW_PART2") == 0) {
            printf("BOTH MFW PARTS FLASHED SUCCESSFULLY!\n");
        }
    }

    libusb_release_interface(h, 0);
    libusb_close(h);
    libusb_exit(ctx);
    return 0;
}
