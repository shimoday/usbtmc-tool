// SPDX-License-Identifier: GPL-2.0
// Copyright (C) 2025 Renesas Electronics Corp.

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <linux/usb/tmc.h>
#include <sys/ioctl.h>

#define ARRAY_SIZE(x)	(sizeof(x) / sizeof((x)[0]))

#define	USBTMC_TOOL_VERSION	"0.1"
#define	USBTMC_TOOL_TIMEOUT	100	/* msec */
#define	USBTMC_TOOL_BUFSIZE	128

static void usage(void)
{
	printf("usbtmc-tool [arguments]\n");
	printf("version %s\n", USBTMC_TOOL_VERSION);
	printf("arguments:\n");
	printf(" -d device name : Use device name (for example /dev/usbtmc0)\n");
	printf(" -k key name    : Key name\n");
	printf(" -r             : Read mode\n");
	printf(" -v             : verbose output\n");
	printf(" -w write value : Write mode with value\n");
	printf("key names: *IDN, VOLT, CURR, OUTP\n");
}

static int usbtmc_tool_make_write_str(char *write_str, size_t bufsize,
				      char *key_name, int is_read, int is_write,
				      char *value_str)
{
	const char *allow_key_names[] = { "*IDN", "VOLT", "CURR", "OUTP" };
	const char *prohibit_write_key_names[] = { "*IDN" };
	int i;

	if (is_write) {
		for (i = 0; i < ARRAY_SIZE(prohibit_write_key_names); i++) {
			if (!strncmp(key_name, allow_key_names[i], strlen(key_name)))
				return 0;
		}
	}

	for (i = 0; i < ARRAY_SIZE(allow_key_names); i++) {
		if (!strncmp(key_name, allow_key_names[i], strlen(key_name)))
			break;
	}
	if (i == ARRAY_SIZE(allow_key_names))
		return 0;

	if (is_read)
		snprintf(write_str, bufsize, "%s?", key_name);
	else	/* is_write */
		snprintf(write_str, bufsize, "%s %s", key_name, value_str);

	return 1;
}

int main(int argc, char *argv[])
{
	char write_str[USBTMC_TOOL_BUFSIZE];
	char read_buf[USBTMC_TOOL_BUFSIZE];
	const char *optstring = "d:k:rvw:";
	int is_read = 0, is_write = 0;
	char *device_name = NULL;
	char *value_str = NULL;
	char *key_name = NULL;
	unsigned int timeout;
	int verbose = 0;
	int opt;
	int ret;
	int fd;

	while ((opt = getopt(argc, argv, optstring)) != -1) {
		switch (opt) {
		case 'd':
			device_name = optarg;
			break;
		case 'k':
			key_name = optarg;
			break;
		case 'r':
			is_read = 1;
			break;
		case 'v':
			verbose = 1;
			break;
		case 'w':
			is_write = 1;
			value_str = optarg;
			break;
		default:
			usage();
			break;
		}
	}

	if (!device_name || !key_name || !(is_read ^ is_write)) {
		usage();
		return 1;
	}

	if (verbose) {
		printf("device_name = %s\n", device_name);
		printf("is_read = %d\n", is_read);
		printf("is_write = %d, value = %s\n", is_write, value_str);
		printf("key_name = %s\n", key_name);
	}

	ret = usbtmc_tool_make_write_str(write_str, USBTMC_TOOL_BUFSIZE,
					 key_name, is_read, is_write,
					 value_str);
	if (!ret) {
		printf("making write_str failed\n");
		return 1;
	}

	if (verbose)
		printf("write_str = %s\n", write_str);

	fd = open(device_name, O_RDWR);
	if (fd < 0) {
		printf("%s failed to open\n", device_name);
		return 2;
	}

	timeout = USBTMC_TOOL_TIMEOUT;
	ret = ioctl(fd, USBTMC_IOCTL_SET_TIMEOUT, &timeout);
	if (ret < 0) {
		printf("%s failed to set timeout\n", device_name);
		goto out;
	}

	ret = write(fd, write_str, strlen(write_str));
	if (ret < 0) {
		printf("Failed to write\n");
		goto out;
	}

	if (is_read) {
		ret = read(fd, read_buf, USBTMC_TOOL_BUFSIZE);
		if (ret < 0) {
			printf("Failed to read\n");
			goto out;
		}
		printf("%s", read_buf);
	}
out:
	close(fd);

	return 0;
}
