/* The one private call libcups uses (Security exports it). */
#include <Security/SecureTransport.h>
extern OSStatus SSLSetDHEEnabled(SSLContextRef context, Boolean enabled);
