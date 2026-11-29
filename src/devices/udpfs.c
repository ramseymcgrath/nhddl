// Implements support for MMCE devices
#include "common.h"
#include "devices/devices.h"
#include "dprintf.h"
#include "ui/ui.h"
#include <errno.h>
#define NEWLIB_PORT_AWARE
#include <fileXio_rpc.h>
#include <kernel.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char udpfsMountpoint[] = "udpfs0:";

// Mirrors ms_netcfg_t and UDPFS_DEVCTL_GET_NETCFG from Neutrino's
// common/include/ministack_netcfg.h (ps2-netplay fork; answered by udpfs_ioman)
#define UDPFS_DEVCTL_GET_NETCFG 0x5501
#define MS_NETCFG_DHCP 0x1
typedef struct {
  uint32_t ip, mask, router, server, lease_s, flags;
} udpfsNetcfg;

// If ministack leased its address with DHCP, writes it to addr (16 bytes) and returns 0.
// Returns -ENOENT for a static address, or the devctl error (e.g. with a udpfs_ioman
// that does not support it).
int udpfsGetDHCPAddress(char *addr) {
  udpfsNetcfg nc;
  int r = fileXioDevctl(udpfsMountpoint, UDPFS_DEVCTL_GET_NETCFG, NULL, 0, &nc, sizeof(nc));
  if (r < 0)
    return r;
  if (!(nc.flags & MS_NETCFG_DHCP))
    return -ENOENT;
  snprintf(addr, 16, "%u.%u.%u.%u", (unsigned)(nc.ip >> 24), (unsigned)(nc.ip >> 16) & 0xff, (unsigned)(nc.ip >> 8) & 0xff,
           (unsigned)nc.ip & 0xff);
  return 0;
}

// Initializes map entries for MMCE devices
int initUDPFSDevices(int newDeviceIdx) {
  DIR *directory;

  int deviceCount = 0;

  // Wait for IOP to initialize device driver
  for (int attempts = 0; attempts < 20; attempts++) {
    sleep(2);
    directory = opendir(udpfsMountpoint);
    if (directory != NULL) {
      closedir(directory);
      uiSplashLogString(LEVEL_INFO_NODELAY, "Found device %s\n", udpfsMountpoint);
      char addr[16];
      if (!udpfsGetDHCPAddress(addr))
        uiSplashLogString(LEVEL_INFO_NODELAY, "PS2 IP address %s (DHCP)\n", addr);

      deviceModeMap[newDeviceIdx].mode = MODE_UDPFS;
      deviceModeMap[newDeviceIdx].index = 0;
      deviceModeMap[newDeviceIdx].mountpoint = strdup(udpfsMountpoint);
      deviceModeMap[newDeviceIdx].scan = &findISO;

      deviceCount++;
      newDeviceIdx++;
      return deviceCount;
    }
  }
  return 0;
}
