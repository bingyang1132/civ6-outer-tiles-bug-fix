#pragma once
#include "GameCode.h"

namespace plotfix {

const char kDecimals[] = "percentages with decimals";
void ResetFractions();
void HookFractions();
void UseFractions(bool on);
bool ReadsFractions();
int Fraction(P effect, unsigned index = 0);
inline int Half(P effect, unsigned index = 0) { return Fraction(effect, index) == 50; }

const int kDistrictSlot = 64;
const int kPersonSlot = 0, kDiscountSlot = 256;
void AddToCity(P city, int slot, int hundredths);
void AddToPlayer(P player, int slot, int hundredths);
int HundredthsOf(P city, int slot);
int HundredthsOfPlayer(P player, int slot);
int OfCity(P city, int yield);
void ForgetCities();
void CitiesCounted();
long long FractionsInCities();

}
