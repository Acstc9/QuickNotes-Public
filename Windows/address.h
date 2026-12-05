// Accept canonical decimal Tailscale IPv4 only. No DNS names or alternate bases.
static int validMac(const W *s) {
    for (int part=0;part<4;part++) {
        unsigned value=0;
        const W *first=s;
        while (*s>='0' && *s<='9') {
            if (s-first==3) return 0;
            value=value*10+(*s++-'0');
        }
        if (first==s || (s-first>1 && *first=='0') || value>255) return 0;
        if ((!part && value!=100) || (part==1 && (value<64 || value>127))) return 0;
        if (part<3 && *s++!='.') return 0;
    }
    return !*s;
}
