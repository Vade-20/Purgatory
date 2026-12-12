#pragma once

#include "CoreMinimal.h"

struct FSoulInquiry
{
	/** Short label for the button (keep under ~22 chars). */
	FString Question;
	FString Answer;
};

/**
 * One soul awaiting judgement.
 * The three axis values describe what sending this soul to HEAVEN says about the judge;
 * sending them to HELL applies the negation. They feed the Arbiter's final ledger.
 */
struct FSoulRecord
{
	FString Name;
	FString Years;
	FString Epithet;
	FString Story;
	TArray<FSoulInquiry> Inquiries;
	FString HeavenEcho;
	FString HellEcho;

	/** + forgiving, - retributive. */
	float Mercy = 0.f;
	/** + judges by consequences (utilitarian), - judges by principle/duty (deontological). */
	float Outcome = 0.f;
	/** + private conscience outranks law, - law and order outrank conscience. */
	float Conscience = 0.f;

	FLinearColor Tint = FLinearColor(0.6f, 0.8f, 1.f);
};

namespace SoulLedger
{
	/** Every soul that can appear. */
	TArray<FSoulRecord> BuildSouls();

	/** A fresh random draw of Count souls from the pool, in random order. */
	TArray<FSoulRecord> DrawRound(int32 Count);
}
