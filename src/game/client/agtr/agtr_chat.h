#ifndef AGTR_CHAT_H
#define AGTR_CHAT_H
#include <cstddef>

// Sohbet satiri gosterilmeden once cagrilir. false donerse satir gizlenir.
// msg yerinde degistirilebilir (kufur filtresi).
bool AGTR_Chat_Filter(int playerIndex, char *msg, size_t size);

// Yerel oyuncunun mermisi bir oyuncuya isabet etti (istemci tahmini)
void AGTR_Snd_OnLocalHit();

// DeathMsg geldi
void AGTR_Snd_OnDeath(int killer, int victim);

#endif
