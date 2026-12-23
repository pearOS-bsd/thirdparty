#include <stdio.h>
#include <pcap/pcap.h>
#include <arpa/inet.h>
int main(void) {
	printf("%s\n", pcap_lib_version());
	pcap_t *p = pcap_open_dead(DLT_EN10MB, 65535);
	const char *f[] = { "tcp port 80", "host 192.168.1.1 and udp", "net 10.0.0.0/8 or arp", "vlan and ip6", "icmp[icmptype] == icmp-echo", "greater 100 and ether broadcast", "portrange 1000-2000", "bad filter ((" };
	for (int i = 0; i < 8; i++) {
		struct bpf_program b;
		if (pcap_compile(p, &b, f[i], 1, PCAP_NETMASK_UNKNOWN)) { printf("%s: %s\n", f[i], pcap_geterr(p)); continue; }
		printf("%s: %u", f[i], b.bf_len);
		for (unsigned k = 0; k < b.bf_len; k++) printf(" {%x,%u,%u,%x}", b.bf_insns[k].code, b.bf_insns[k].jt, b.bf_insns[k].jf, b.bf_insns[k].k);
		printf("\n");
		pcap_freecode(&b);
	}
	pcap_dumper_t *d = pcap_dump_open(p, "cl.pcap");
	struct pcap_pkthdr h = { { 100, 5 }, 60, 60 }; unsigned char pkt[60] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 2, 0, 0, 0, 0, 1, 8, 6 };
	pcap_dump((u_char *)d, &h, pkt); pcap_dump_close(d); pcap_close(p);
	char e[PCAP_ERRBUF_SIZE];
	p = pcap_open_offline("cl.pcap", e);
	struct pcap_pkthdr *rh; const u_char *rp;
	while (pcap_next_ex(p, &rh, &rp) == 1) printf("packet %u %u %ld dlt %s version %d.%d\n", rh->caplen, rh->len, (long)rh->ts.tv_sec, pcap_datalink_val_to_name(pcap_datalink(p)), pcap_major_version(p), pcap_minor_version(p));
	pcap_close(p); remove("cl.pcap");
	for (int i = -12; i <= 1; i++) printf("%s\n", pcap_statustostr(i));
	return 0;
}
