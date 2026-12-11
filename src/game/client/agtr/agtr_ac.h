#ifndef AGTR_AC_H
#define AGTR_AC_H

// AGTR hile engelleyici (istemci tarafi)
// Sunucu "agtr_ac_challenge <nonce>" gonderir, istemci tarar ve
// "agtr_ac_resp <nonce> <bayraklar> <surum> <imza>" ile cevap verir.
void AGTR_AC_Init();

#endif
