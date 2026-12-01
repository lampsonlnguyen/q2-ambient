/* SPDX-License-Identifier: GPL-3.0-only */
#include "keytone.h"
#include <assert.h>
static int check(const char *s){FILE *f=tmpfile();assert(f);fputs(s,f);rewind(f);int n=keytone_allowed(f);fclose(f);return n;}
int main(void){
 assert(!keytone_allowed(NULL));
 assert(check("[SYSSET]\nKEYTONE=1\n[IPOD]\nKEYTONEHP=1\n"));
 assert(check(" [IPOD] \r\n KEYTONEHP = 1 \r\n[SYSSET]\nKEYTONE=1\n"));
 assert(!check("[SYSSET]\nKEYTONE=1\n"));
 assert(!check("[SYSSET]\nKEYTONE=0\n[IPOD]\nKEYTONEHP=1\n"));
 assert(!check("[SYSSET]\nKEYTONE=1\n[IPOD]\nKEYTONEHP=0\n"));
 assert(!check("[SYSSET]\nKEYTONE=1\n[Q2POD]\nKEYTONEHP=1\n"));
 assert(!check("[SYSSET]\nKEYTONE=1bad\n[IPOD]\nKEYTONEHP=1\n"));
 puts("Key tone preference checks passed");return 0;
}
