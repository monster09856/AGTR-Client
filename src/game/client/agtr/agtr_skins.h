#ifndef AGTR_SKINS_H
#define AGTR_SKINS_H
#include <string>
#include <vector>

struct model_s;
struct cl_entity_s;

// Secili skin paketinde bu silah modeli varsa onu, yoksa orijinali dondurur.
// Paketler: <oyun>/models/agtr_skins/<paket>/v_*.mdl (ve p_*.mdl)
struct model_s *AGTR_Skin_Replace(struct model_s *orig);

// Elde tutulan silaha parlama efekti uygular / kaldirir
void AGTR_Skin_ApplyViewModelFx(struct cl_entity_s *vm);

// Oyuncunun kendi HL silah modellerinden AGTR damgali renk paketlerini uretir
// (models/agtr_skins/AGTR_*/). Uretilen dosya sayisini dondurur.
int AGTR_Skin_GenerateAgtrPacks(bool force);

// Kurulu paketlerin klasor adlari
std::vector<std::string> AGTR_Skin_ListPacks();

#endif
