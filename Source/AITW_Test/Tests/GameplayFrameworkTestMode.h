// Защищаем заголовок от повторного включения.
#pragma once

// Подключаем базовый тип серверных правил игры.
#include "GameFramework/GameModeBase.h"
// Сгенерированный заголовок UE должен идти последним среди include.
#include "GameplayFrameworkTestMode.generated.h"

// Регистрируем класс для выбора GameMode при запуске PIE и через параметр travel ?game=.
UCLASS()
// Этот GameMode нужен только тестовому сценарию. Карты проекта его не используют.
class AGameplayFrameworkTestMode final : public AGameModeBase
{ // Открываем определение тестового режима.
	// Вставляем объявления, сгенерированные Unreal Header Tool.
	GENERATED_BODY()

// Открываем доступ к конструктору и серверному методу респавна.
public:
	// Конструктор задаёт класс игрового Pawn и вид смены карты.
	AGameplayFrameworkTestMode();
	// Переопределяем штатную точку входа, чтобы выбирать места появления без PlayerStart.
	virtual void RestartPlayer(AController* NewPlayer) override;
}; // Завершаем определение тестового режима.
