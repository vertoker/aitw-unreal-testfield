// Подключаем объявление тестового GameMode.
#include "GameplayFrameworkTestMode.h"
// Используем готовый Character со стандартными компонентами и репликацией.
#include "GameFramework/Character.h"
// Получаем PlayerState через переданный серверный контроллер.
#include "GameFramework/Controller.h"
// Читаем ID игрока, чтобы развести точки появления.
#include "GameFramework/PlayerState.h"

// Настраиваем значения по умолчанию у тестового GameMode.
AGameplayFrameworkTestMode::AGameplayFrameworkTestMode()
{ // Здесь задаются правила тестового сеанса.
	// Каждый игрок получает Pawn класса ACharacter.
	DefaultPawnClass = ACharacter::StaticClass();
	// Проверяем обычную смену карты с переподключением клиентов.
	bUseSeamlessTravel = false;
} // Остальные классы framework берём из AGameModeBase.

// Сервер вызывает этот метод при входе игрока и при респавне.
void AGameplayFrameworkTestMode::RestartPlayer(AController* NewPlayer)
{ // Выбираем место появления для этого контроллера.
	// В сценарии оба игрока уже имеют PlayerState к моменту появления.
	if (const APlayerState* State = NewPlayer ? NewPlayer->GetPlayerState<APlayerState>() : nullptr)
	{ // Используем только контроллер, для которого известен ID игрока.
		// Разносим две точки по X, чтобы капсулы игроков не пересекались при спавне.
		const double SpawnX = 400.0 * (State->GetPlayerId() % 2);
		// Базовый GameMode создаёт Pawn и передаёт управление контроллеру.
		RestartPlayerAtTransform(NewPlayer, FTransform(FVector(SpawnX, 0.0, 300.0)));
	} // На тестовом сервере PlayerState есть у обоих вошедших игроков.
} // Завершаем серверный RestartPlayer.
