/*
 * The private constants and the one structure of xnu (sys/socket_private.h,
 * sys/sockio_private.h, net/if.h; xnu-12377.121.6) that libpcap's Darwin code uses and
 * the public SDK leaves out.
 */
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>

#define SO_TRAFFIC_CLASS	0x1086
#define SO_TC_BK_SYS		100
#define SO_TC_BK		200
#define SO_TC_BE		0
#define SO_TC_RD		300
#define SO_TC_OAM		400
#define SO_TC_AV		500
#define SO_TC_RV		600
#define SO_TC_VI		700
#define SO_TC_VO		800
#define SO_TC_CTL		900
#define SO_TC_NETSVC_SIG	(10000 + 2)

#define IF_DESCSIZE		128
struct if_descreq {
	char		ifdr_name[IFNAMSIZ];
	u_int32_t	ifdr_len;
	u_int8_t	ifdr_desc[IF_DESCSIZE];
};
#define SIOCSIFDESC		_IOWR('i', 143, struct if_descreq)
#define SIOCGIFDESC		_IOWR('i', 144, struct if_descreq)
