// Тест требует API редактора и запускается через Unreal Automation.
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

// Подключаем тестовый GameMode с Character в качестве Pawn.
#include "GameplayFrameworkTestMode.h"
// Проверяем стандартные компоненты и их связь с персонажем.
#include "Components/CapsuleComponent.h"
// Проверяем, к чему прикреплён SkeletalMeshComponent.
#include "Components/SkeletalMeshComponent.h"
// Получаем редакторский мир и управляем запуском PIE.
#include "Editor.h"
// Работаем с GameInstance, принадлежащим конкретному игровому контексту.
#include "Engine/GameInstance.h"
// Перечисляем контексты миров и проверяем их сетевые режимы.
#include "Engine/World.h"
// Перебираем реплики персонажей в конкретном мире.
#include "EngineUtils.h"
// Проверяем Character как Pawn с дополнительными компонентами.
#include "GameFramework/Character.h"
// Проверяем компонент движения и капсулу, которой он управляет.
#include "GameFramework/CharacterMovementComponent.h"
// Проверяем реплицируемый список участников матча.
#include "GameFramework/GameStateBase.h"
// Проверяем локальный и серверный PlayerController.
#include "GameFramework/PlayerController.h"
// Сопоставляем одного игрока между мирами по его реплицируемому ID.
#include "GameFramework/PlayerState.h"
// Используем реальное время для таймаутов независимо от игрового времени.
#include "HAL/PlatformTime.h"
// Объявляем тест и добавляем команды, выполняемые по кадрам.
#include "Misc/AutomationTest.h"
// Проверяем наличие карт до запуска PIE.
#include "Misc/PackageName.h"
// Задаём тип, карту и параметры запуска PIE.
#include "PlayInEditorDataTypes.h"
// Создаём временные параметры игрового сеанса.
#include "Settings/LevelEditorPlaySettings.h"
// Сравниваем идентичность UObject между фазами без сильных ссылок.
#include "UObject/ObjectKey.h"

// Прячем служебные типы и функции внутри этого файла.
namespace
{ // Общие данные сценария.
	// Карты движка доступны независимо от содержимого пользовательских уровней.
	constexpr TCHAR StartMap[] = TEXT("/Engine/Maps/Templates/Template_Default");
	// Сервер загрузит второй уровень обычным ServerTravel.
	constexpr TCHAR TravelMap[] = TEXT("/Engine/Maps/Templates/TimeOfDay_Default");
	// Два клиента позволяют отдельно увидеть своего и чужого игрока.
	constexpr int32 PlayerCount = 2;
	// Ограничиваем ожидание подключения, загрузки карты и репликации.
	constexpr double TimeoutSeconds = 45.0;

	// Данные одного PIE-мира, пригодные для чтения в текущем кадре.
	struct FGameplayWorld
	{ // Сырые указатели живут только до завершения текущего вызова.
		// Номер PIE-контекста переживает смену его UWorld.
		int32 Instance = INDEX_NONE;
		// Храним указатель на текущий игровой мир этого контекста.
		UWorld* World = nullptr;
		// На сервере видны контроллеры обоих игроков, у клиента виден его собственный.
		TMap<int32, APlayerController*> Controllers;
		// В каждом мире ожидаем по персонажу для каждого из двух PlayerState.
		TMap<int32, ACharacter*> Characters;
	}; // Данные заново собираются при каждом опросе.

	// Запоминаем идентичность объектов для сравнения на следующей фазе.
	struct FGameplayObjects
	{ // FObjectKey не удерживает объект от GC и различает повторно использованные адреса.
		// Запоминаем конкретный GameInstance текущего PIE-контекста.
		FObjectKey GameInstance;
		// Запоминаем текущий UWorld.
		FObjectKey World;
		// На клиенте ключ GameMode пуст, поскольку экземпляр есть только на сервере.
		FObjectKey GameMode;
		// У каждого мира свой экземпляр GameState.
		FObjectKey GameState;
		// На клиенте сохраняем ключ контроллера только для локального игрока.
		TMap<int32, FObjectKey> Controllers;
		// Храним реплицируемое состояние обоих участников.
		TMap<int32, FObjectKey> PlayerStates;
		// Храним ключи персонажей и их основных компонентов по ID игрока.
		TMap<int32, TArray<FObjectKey>> Characters;
	}; // Эти данные переживают смену карты и уничтожение объектов.

	// Собираем игровые данные после BeginPlay и получения реплик обоих игроков.
	TArray<FGameplayWorld> ReadWorlds(const TCHAR* Map)
	{ // Возвращаем только полностью готовую группу из трёх миров.
		// Каждый кадр читаем текущие миры заново, поскольку travel меняет UWorld.
		TArray<FGameplayWorld> Worlds;
		// Редактор, сервер и оба клиента находятся в одном процессе.
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{ // Выбираем игровой контекст нужной карты.
			// Берём текущий UWorld из контекста, а не из глобального GWorld.
			UWorld* World = Context.World();
			// Пропускаем редакторский мир и контексты без запущенной игры.
			if (Context.WorldType != EWorldType::PIE || !World || !World->HasBegunPlay())
			{ // В этих мирах нет готового игрового состояния.
				// Продолжаем просмотр остальных контекстов.
				continue;
			} // Далее читаем только запущенный PIE-мир.

			// Убираем временный префикс PIE для сравнения с именем исходной карты.
			const FString Package = UWorld::StripPIEPrefixFromPackageName(World->GetPackage()->GetName(), World->StreamingLevelsPrefix);
			// GameState может появиться на клиенте позже самого мира.
			const AGameStateBase* GameState = World->GetGameState();
			// Ждём нужную карту и оба PlayerState.
			if (Package != Map || !World->GetGameInstance() || !GameState || GameState->PlayerArray.Num() != PlayerCount)
			{ // Этот мир ещё не готов к проверке.
				// Продолжаем просмотр и повторим опрос на следующем кадре.
				continue;
			} // Мир загрузил нужный уровень и узнал об обоих игроках.

			// Собираем доступные контроллеры и персонажей только из этого мира.
			FGameplayWorld View{Context.PIEInstance, World};
			// Перебираем PlayerController, известные этому миру.
			for (auto It = World->GetPlayerControllerIterator(); It; ++It)
			{ // Для каждого контроллера проверяем, что possession уже состоялся.
				// Итератор хранит слабую ссылку на контроллер.
				APlayerController* Controller = It->Get();
				// Связываем контроллер с реплицируемой идентичностью игрока.
				const APlayerState* State = Controller ? Controller->GetPlayerState<APlayerState>() : nullptr;
				// Ждём готовую связку контроллер, PlayerState и управляемый Pawn.
				if (State && Cast<ACharacter>(Controller->GetPawn()))
				{ // Контроллер уже управляет Character.
					// Ключ ID позволяет сопоставить объекты с тем же игроком в другом мире.
					View.Controllers.Add(State->GetPlayerId(), Controller);
				} // Контроллер без готового Pawn попадёт в выборку на следующем кадре.
			} // Закончили собирать контроллеры.

			// Перебираем серверных персонажей или их клиентские реплики.
			for (ACharacter* Character : TActorRange<ACharacter>(World))
			{ // На клиенте PlayerState есть и у персонажа, чей контроллер сюда не реплицируется.
				// PlayerState указывает, какому участнику принадлежит этот Pawn.
				if (const APlayerState* State = Character->GetPlayerState())
				{ // У персонажа уже известен ID игрока.
					// Запоминаем персонажа этого участника.
					View.Characters.Add(State->GetPlayerId(), Character);
				} // Ждём репликацию PlayerState для остальных персонажей.
			} // Закончили собирать персонажей.

			// На выделенном сервере ждём два контроллера, на клиенте один.
			const int32 ExpectedControllers = World->GetNetMode() == NM_DedicatedServer ? PlayerCount : 1;
			// Добавляем мир, только когда нужные контроллеры и оба персонажа готовы.
			if (View.Controllers.Num() == ExpectedControllers && View.Characters.Num() == PlayerCount)
			{ // Этот контекст можно проверять.
				// Переносим собранные данные в результат текущего кадра.
				Worlds.Add(MoveTemp(View));
			} // Неполные данные снова опрашиваются после следующего сетевого обновления.
		} // Обошли все контексты процесса.
		// Возвращаем только те миры, которые готовы ответить на проверки.
		return Worlds;
	} // Сюда не попадает редакторский мир.

	// Снимаем отпечатки объектов текущего кадра, не удерживая их в памяти.
	FGameplayObjects Capture(const FGameplayWorld& View)
	{ // Сохраняем идентичность объектов этого PIE-контекста.
		// Создаём пустой снимок.
		FGameplayObjects Objects;
		// Запоминаем GameInstance до смены карты.
		Objects.GameInstance = FObjectKey(View.World->GetGameInstance());
		// Запоминаем текущий игровой мир.
		Objects.World = FObjectKey(View.World);
		// Запоминаем GameMode на сервере и отсутствие его экземпляра на клиенте.
		Objects.GameMode = FObjectKey(View.World->GetAuthGameMode());
		// Запоминаем GameState.
		Objects.GameState = FObjectKey(View.World->GetGameState());
		// Добавляем ключи локально доступных контроллеров.
		for (const auto& Pair : View.Controllers)
		{ // В паре хранятся ID игрока и соответствующий контроллер.
			// Сохраняем ключ контроллера для того же ID.
			Objects.Controllers.Add(Pair.Key, FObjectKey(Pair.Value));
		} // Повторяем для каждого доступного контроллера.
		// Добавляем PlayerState и персонажей обоих игроков.
		for (const auto& Pair : View.Characters)
		{ // В паре хранятся ID игрока и соответствующий Character.
			// Получаем персонажа для чтения его компонентов.
			const ACharacter* Character = Pair.Value;
			// Сохраняем ключ PlayerState, на который ссылается персонаж.
			Objects.PlayerStates.Add(Pair.Key, FObjectKey(Character->GetPlayerState()));
			// Храним отдельно ключи актёра, капсулы, меша и движения.
			Objects.Characters.Add(Pair.Key, {FObjectKey(Character), FObjectKey(Character->GetCapsuleComponent()),
				// Последние два элемента относятся к мешу и движению.
				FObjectKey(Character->GetMesh()), FObjectKey(Character->GetCharacterMovement())});
		} // Сохраняем эти данные для обоих игроков.
		// Возвращаем снимок, пригодный для сравнения в следующей фазе.
		return Objects;
	} // Жизнь объектов от снимка не зависит.

	// Проверяем связи и репликацию отдельно для каждого игрового мира.
	void CheckWorld(FAutomationTestBase& Test, const FGameplayWorld& View)
	{ // Здесь данные уже прошли ожидание BeginPlay и репликации.
		// Отличаем выделенный сервер от клиентов.
		const bool bServer = View.World->GetNetMode() == NM_DedicatedServer;
		// На выделенном сервере ожидаем авторитет, у остальных миров роль клиента.
		Test.TestTrue(TEXT("PIE world is a dedicated server or a network client"), bServer || View.World->GetNetMode() == NM_Client);
		// Экземпляр GameMode есть только у сервера.
		Test.TestTrue(TEXT("The test GameMode only lives on the server"), bServer
			// Сервер должен использовать тестовый класс, клиент не имеет авторитетного GameMode.
			? View.World->GetAuthGameMode<AGameplayFrameworkTestMode>() != nullptr : View.World->GetAuthGameMode() == nullptr);
		// Обратная связь от GameInstance должна вести в тот же игровой контекст.
		Test.TestTrue(TEXT("GameInstance reports its current UWorld"), View.World->GetGameInstance()->GetWorld() == View.World);
		// GameState существует в каждом мире, но авторитетен только на сервере.
		const AGameStateBase* GameState = View.World->GetGameState();
		// Сравниваем сетевую роль GameState с ролью этого мира.
		Test.TestEqual(TEXT("GameState authority follows the world"), GameState->HasAuthority(), bServer);

		// Проверяем игрока глазами сервера или одного из клиентов.
		for (const auto& Pair : View.Characters)
		{ // Один и тот же ID связывает реплики, хотя указатели в разных мирах различны.
			// Character является Pawn, которым может управлять контроллер.
			const ACharacter* Character = Pair.Value;
			// По ID ищем контроллер игрока именно в этом мире.
			APlayerController* Controller = View.Controllers.FindRef(Pair.Key);
			// На клиенте его контроллер локальный, на выделенном сервере оба удалённые.
			Test.TestTrue(TEXT("Controller local status follows the world"), !Controller || Controller->IsLocalController() == !bServer);
			// Possession можно читать со стороны персонажа и со стороны контроллера.
			Test.TestTrue(TEXT("Pawn and Controller agree on possession"), Character->GetController() == Controller
				// У реплики чужого Pawn на клиенте этого контроллера нет.
				&& (!Controller || Controller->GetPawn() == Character));
			// На сервере и у владельца Pawn связан с PlayerController через Owner.
			Test.TestTrue(TEXT("Possessed Pawn is owned by its Controller"), !Controller || Character->GetOwner() == Controller);
			// PlayerState виден даже там, где нет PlayerController.
			const APlayerState* State = Character->GetPlayerState();
			// Проверяем членство в списке игроков этого мира.
			Test.TestTrue(TEXT("Pawn PlayerState appears in GameState PlayerArray"), GameState->PlayerArray.Contains(State));
			// Если контроллер доступен, он и Pawn должны ссылаться на один PlayerState.
			Test.TestTrue(TEXT("Pawn and Controller share a PlayerState"), !Controller || Controller->GetPlayerState<APlayerState>() == State);
			// Сервер авторитетен, владелец видит AutonomousProxy, другой клиент видит SimulatedProxy.
			const ENetRole ExpectedRole = bServer ? ROLE_Authority : (Controller ? ROLE_AutonomousProxy : ROLE_SimulatedProxy);
			// Проверяем сетевую роль этой копии персонажа.
			Test.TestEqual(TEXT("Character role follows authority and ownership"), Character->GetLocalRole(), ExpectedRole);
			// Получаем три стандартных компонента ACharacter.
			const UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
			// Меш отвечает за визуальное представление персонажа.
			const USkeletalMeshComponent* Mesh = Character->GetMesh();
			// Компонент движения работает с корневой капсулой.
			const UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
			// Для всех трёх компонентов владельцем является Character, локальный для этого мира.
			Test.TestTrue(TEXT("Character owns its registered capsule, mesh and movement"), Capsule && Mesh && Movement
				// Проверяем UObject-связи компонентов с актёром через GetOwner.
				&& Capsule->GetOwner() == Character && Mesh->GetOwner() == Character && Movement->GetOwner() == Character
				// Зарегистрированные компоненты участвуют в работе этого мира.
				&& Capsule->IsRegistered() && Mesh->IsRegistered() && Movement->IsRegistered());
			// Проверяем иерархию сцены и компонент, который реально перемещается.
			Test.TestTrue(TEXT("Capsule is the root, mesh parent and movement target"), Capsule && Mesh && Movement
				// Капсула является корнем, родителем меша и UpdatedComponent движения.
				&& Character->GetRootComponent() == Capsule && Mesh->GetAttachParent() == Capsule && Movement->UpdatedComponent == Capsule);
		} // Проверили обе копии игроков, видимые в этом мире.
	} // Завершаем проверку одного контекста.

	// Сценарий выполняется по кадрам, чтобы PIE, сеть и загрузка могли продолжать работу.
	class FGameplayScenario final : public IAutomationLatentCommand
	{ // Между кадрами храним ключи объектов и текущую фазу.
	// Открываем конструктор и метод, который вызывает Automation.
	public:
		// Ссылаемся на текущий тест и задаём таймаут первой фазы.
		FGameplayScenario(FAutomationTestBase& InTest, const UWorld& InEditorWorld)
			// Сохраняем доступ к проверкам и логу.
			: Test(InTest)
			// Запоминаем редакторский мир для проверки после остановки PIE.
			, EditorWorld(&InEditorWorld)
		{ // Остальные поля инициализируются при объявлении.
		} // Сценарий пока ожидает подключения игроков.

		// Automation вызывает Update, пока команда не вернёт true.
		virtual bool Update() override
		{ // Разделяем остановку PIE и активные игровые фазы.
			// После запроса остановки ждём, пока редактор закроет игровые миры.
			if (Phase == EPhase::Stopping)
			{ // Каждый кадр проверяем, закончил ли редактор PIE.
				// Успешная остановка завершает команду.
				if (!GEditor->IsPlaySessionInProgress())
				{ // Возвращаемся к обычному редакторскому миру.
					// Проверяем, что редакторский контекст остался на месте.
					Test.TestTrue(TEXT("The same editor world survives PIE"), FObjectKey(GEditor->GetEditorWorldContext().World()) == EditorWorld);
					// Тесту больше не нужны кадры.
					return true;
				} // Иначе ждём завершения PIE.
				// Ограничиваем ожидание на случай проблемы с остановкой.
				if (FPlatformTime::Seconds() > Deadline)
				{ // PIE не завершился за отведённое время.
					// Записываем конкретную причину сбоя.
					Test.AddError(TEXT("Timed out while ending the test PIE session."));
					// Возвращаем управление Automation с записанной ошибкой.
					return true;
				} // Таймаут остановки ещё не истёк.
				// Продолжаем ждать на следующем кадре.
				return false;
			} // Остальные фазы требуют игровых миров.

			// При входе ждём первую карту. После команды travel ждём вторую.
			const TCHAR* Map = Phase == EPhase::Joining ? StartMap : TravelMap;
			// Берём только те контексты, где уже видны оба участника.
			const TArray<FGameplayWorld> Worlds = ReadWorlds(Map);
			// К респавну также ждём замены Pawn в каждом мире.
			if (Worlds.Num() != PlayerCount + 1 || (Phase == EPhase::Respawning && !HasNewCharacters(Worlds)))
			{ // Сеть или загрузка ещё не дошли до нужного состояния.
				// Если время истекло, сообщаем, на какой карте и фазе это произошло.
				if (FPlatformTime::Seconds() > Deadline)
				{ // Сценарий не может перейти дальше.
					// Пишем стадию и число готовых контекстов, чтобы найти сбой в логе PIE.
					Test.AddError(FString::Printf(TEXT("Timed out in %s on %s (%d ready worlds)."), PhaseName(), Map, Worlds.Num()));
					// Даже при ошибке останавливаем созданный тестом сеанс.
					Stop();
				} // В следующем кадре продолжаем игру или ждём остановку PIE.
				// Возвращаем управление игровому циклу.
				return false;
			} // Все нужные миры готовы.

			// Находим выделенный сервер. Команды travel и респавна пойдут через него.
			const FGameplayWorld* Server = Worlds.FindByPredicate([](const FGameplayWorld& View)
			{ // Предикат ищет мир с серверным сетевым режимом.
				// Смотрим NetMode, независимо от порядкового номера PIE.
				return View.World->GetNetMode() == NM_DedicatedServer;
			}); // Заканчиваем поиск сервера.
			// Проверяем наличие ожидаемой топологии PIE перед вызовом серверных методов.
			if (!Test.TestNotNull(TEXT("There is a dedicated PIE server"), Server))
			{ // Без авторитета продолжить сценарий нельзя.
				// Просим завершить запущенный тестом PIE.
				Stop();
				// Ждём окончания сеанса на следующих кадрах.
				return false;
			} // Выделенный сервер найден.

			// Проверяем тип режима до использования его серверных методов.
			if (!Test.TestNotNull(TEXT("The dedicated server uses the test GameMode"), Server->World->GetAuthGameMode<AGameplayFrameworkTestMode>()))
			{ // Без тестового режима нельзя проверить заданные правила travel и респавна.
				// Останавливаем именно тот PIE-сеанс, который создали для теста.
				Stop();
				// Ждём завершения сеанса в следующих кадрах.
				return false;
			} // Сервер использует ожидаемый класс GameMode.

			// Один и тот же набор проверок выполняем при входе, после travel и после респавна.
			Test.AddInfo(FString::Printf(TEXT("%s: %s, dedicated server and two PIE clients."), PhaseName(), Map));
			// Считаем разные GameInstance и владельцев клиентских контроллеров.
			TSet<FObjectKey> Instances;
			// Собираем ID игроков, управляющих персонажами с клиентской стороны.
			TSet<int32> ClientIds;
			// Обходим все три мира, включая обе клиентские стороны.
			for (const FGameplayWorld& View : Worlds)
			{ // Проверяем объекты и possession в текущем мире.
				// Считаем отдельные экземпляры GameInstance без удержания их в памяти.
				Instances.Add(FObjectKey(View.World->GetGameInstance()));
				// Только клиентский мир имеет контроллер своего локального игрока.
				if (View.World->GetNetMode() == NM_Client)
				{ // ReadWorlds уже подтвердил, что в этом мире один контроллер.
					// Передаём его ID для сопоставления с участником на сервере.
					const int32 ClientId = View.Controllers.CreateConstIterator().Key();
					// Сервер должен иметь контроллер того же участника.
					Test.TestTrue(TEXT("Client's player is present on the server"), Server->Controllers.Contains(ClientId));
					// После обхода в наборе должны оказаться два разных ID.
					ClientIds.Add(ClientId);
				} // На выделенном сервере локального игрока нет.
				// Пишем в лог сетевую роль и фактическую численность объектов этого мира.
				Test.AddInfo(FString::Printf(TEXT("PIE %d (%s): GameMode=%s, Controller=%d, PlayerState=%d, Character=%d."),
					// Даже при одном процессе номера PIE различают миры.
					View.Instance, View.World->GetNetMode() == NM_DedicatedServer ? TEXT("server") : TEXT("client"),
					// GameState содержит список состояний игроков, видимых в этом мире.
					*GetNameSafe(View.World->GetAuthGameMode()), View.Controllers.Num(), View.World->GetGameState()->PlayerArray.Num(), View.Characters.Num()));
				// Проверяем сетевые роли, контроллеры, персонажей и компоненты.
				CheckWorld(Test, View);
				// Снимаем ключи объектов для сравнения с предыдущей фазой.
				CheckAndCapture(View);
			} // Снимки всех миров готовы.
			// Экземпляр GameInstance есть у сервера и независимо у каждого клиента.
			Test.TestEqual(TEXT("Every PIE world has its own GameInstance"), Instances.Num(), Worlds.Num());
			// Клиенты управляют разными игроками, а не наблюдают один контроллер.
			Test.TestEqual(TEXT("The two clients own different players"), ClientIds.Num(), PlayerCount);

			// После входа начинаем смену карты.
			if (Phase == EPhase::Joining)
			{ // Сервер вызывает ServerTravel и сообщает клиентам, куда переподключаться.
				// Указываем тот же GameMode и просим открыть сетевой порт на новой карте.
				const FString URL = FString::Printf(TEXT("%s?listen?game=%s"), TravelMap, *AGameplayFrameworkTestMode::StaticClass()->GetPathName());
				// Относительный URL сохраняет порт PIE-сервера. Режим travel остаётся non-seamless.
				if (!Test.TestTrue(TEXT("ServerTravel starts"), Server->World->ServerTravel(URL, false)))
				{ // Не ждём загрузку, если сервер отклонил команду.
					// Завершаем PIE сразу.
					Stop();
					// Даём редактору кадр для остановки.
					return false;
				} // Сервер принял команду travel.
				// Теперь ждём, когда новый уровень будет готов во всех мирах.
				SetPhase(EPhase::Travelling);
			} // Переходим к ожиданию новой карты.
			else if (Phase == EPhase::Travelling) // После смены карты запускаем респавн одного из игроков.
			{ // Работаем с одним серверным контроллером.
				// Выбираем игрока по ID и используем тот же ID во всех PIE-мирах.
				RespawnId = Server->Controllers.CreateConstIterator().Key();
				// Серверный контроллер останется тем же после замены Pawn.
				APlayerController* Controller = Server->Controllers.FindRef(RespawnId);
				// Берём старый Pawn, пока контроллер ещё им управляет.
				APawn* PreviousPawn = Controller->GetPawn();
				// Сначала прекращаем possession.
				Controller->UnPossess();
				// Уничтожаем старый актёр на сервере, чтобы это увидели и клиенты.
				PreviousPawn->Destroy();
				// GameMode создаёт новый Pawn и передаёт его тому же контроллеру.
				Server->World->GetAuthGameMode()->RestartPlayer(Controller);
				// Теперь ждём, пока замена дойдёт до обоих клиентов.
				SetPhase(EPhase::Respawning);
			} // Переходим к ожиданию нового Pawn.
			else // После проверенного респавна больше игровых действий нет.
			{ // Закрываем только PIE-сеанс, который запустил этот тест.
				// Переходим к ожиданию остановки редактором.
				Stop();
			} // Готовы отдать текущий кадр движку.
			// Automation вызовет Update снова.
			return false;
		} // Заканчиваем обработку кадра.

	// Скрываем внутренние фазы и временные данные сценария.
	private:
		// Состояния следуют порядку вход, смена карты, респавн и остановка.
		enum class EPhase { Joining, Travelling, Respawning, Stopping };
		// Возвращаем подпись активной фазы для лога и диагностики таймаута.
		const TCHAR* PhaseName() const
		{ // Вызовы с активной игрой всегда относятся к одной из трёх фаз.
			// Для первой фазы подписываем вход, затем смену карты или респавн.
			return Phase == EPhase::Joining ? TEXT("Join") : (Phase == EPhase::Travelling ? TEXT("After non-seamless travel") : TEXT("After respawn"));
		} // Возвращаем статическую строку, которую не нужно освобождать.

		// Меняем фазу и заводим для неё новый таймер.
		void SetPhase(EPhase Next)
		{ // У каждой операции свой запас реального времени.
			// Сохраняем новое состояние.
			Phase = Next;
			// Отсчитываем таймаут от начала этой фазы.
			Deadline = FPlatformTime::Seconds() + TimeoutSeconds;
		} // Теперь следующий Update будет ждать результат новой фазы.

		// Просим редактор остановить нашу игру и ждём завершения в Update.
		void Stop()
		{ // Запрос будет обработан редактором при следующем тике.
			// Если сеанс уже запущен, окно PIE потребует его данные при закрытии.
			if (GEditor->IsPlayingSessionInEditor())
			{ // Используем штатную остановку активного сеанса.
				// Редактор сам освободит контексты миров и окна PIE.
				GEditor->RequestEndPlayMap();
			} // Активный сеанс остановится на следующем тике.
			// Если запуск только ожидает в очереди, можно отменить сам запрос.
			else if (GEditor->IsPlaySessionRequestQueued())
			{ // Сеанс ещё не успел создать окна.
				// Снимаем отложенный запуск.
				GEditor->CancelRequestPlaySession();
			} // Запущенный сеанс никогда не отменяем через CancelRequestPlaySession.
			// Заводим отдельный таймаут остановки.
			SetPhase(EPhase::Stopping);
		} // Остановка работает и при ошибке на одной из фаз.

		// Ждём, пока каждый мир увидит нового персонажа.
		bool HasNewCharacters(const TArray<FGameplayWorld>& Worlds) const
		{ // Клиентские копии могут обновиться позже серверного персонажа.
			// Проверяем каждый игровой контекст независимо.
			for (const FGameplayWorld& View : Worlds)
			{ // Сравниваем текущее состояние с состоянием после travel.
				// Находим новый или ещё старый экземпляр по ID игрока.
				const ACharacter* Character = View.Characters.FindRef(RespawnId);
				// Из сохранённого снимка берём набор ключей Pawn и компонентов.
				const FGameplayObjects* Context = Previous.Find(View.Instance);
				// Если контекст сменился неожиданно, сработает таймаут вместо разыменования пустого указателя.
				const TArray<FObjectKey>* Before = Context ? Context->Characters.Find(RespawnId) : nullptr;
				// Первый ключ соответствует старому Pawn.
				if (!Character || !Before || FObjectKey(Character) == (*Before)[0])
				{ // Как минимум один игровой мир ещё не увидел замену.
					// Продолжаем ждать репликацию.
					return false;
				} // В этом контексте уже появился новый Pawn.
			} // Обошли сервер и оба клиента.
			// Все три мира увидели результат респавна.
			return true;
		} // Теперь можно сравнить снимки и проверить связи объектов.

		// Сравниваем идентичность framework-объектов между фазами в пределах одного PIE-контекста.
		void CheckAndCapture(const FGameplayWorld& View)
		{ // Первый снимок создаём при входе. После travel обновляем его для респавна.
			// Читаем текущие ключи объектов.
			FGameplayObjects Now = Capture(View);
			// Добавляем ключ PIEInstance, чтобы travel сменил UWorld, но сохранил пару снимков.
			if (const FGameplayObjects* Before = Previous.Find(View.Instance))
			{ // Этот контекст уже был виден на предыдущей фазе.
				// При смене карты и при респавне GameInstance остаётся тем же.
				Test.TestTrue(TEXT("GameInstance survives travel and respawn"), Now.GameInstance == Before->GameInstance);
				// После обычного travel экземпляры мира и матчевого состояния новые.
				if (Phase == EPhase::Travelling)
				{ // Сравниваем старую и новую карту.
					// UWorld и GameState относятся к конкретному уровню.
					Test.TestTrue(TEXT("Travel creates a new UWorld and GameState"), Now.World != Before->World && Now.GameState != Before->GameState);
					// Проверяем GameMode на сервере, поскольку у клиента ключ пуст.
					if (View.World->GetNetMode() == NM_DedicatedServer)
					{ // Только сервер действительно меняет экземпляр GameMode.
						// Новый уровень получил новый серверный GameMode.
						Test.TestTrue(TEXT("Travel creates a new server GameMode"), Now.GameMode != Before->GameMode);
					} // Клиент проверен отдельно: GameMode у него отсутствует.
					// Ключи актёров должны быть новыми даже при повторном использовании ID игрока.
					for (const auto& Pair : Now.Controllers)
					{ // Для каждого нового контроллера ищем соответствующий старый ключ.
						// Непрерывность игрового контекста не означает сохранение самого контроллера.
						Test.TestFalse(TEXT("Non-seamless travel replaces PlayerController"), Before->Controllers.FindKey(Pair.Value) != nullptr);
					} // Все доступные этому миру контроллеры проверены.
					// Участники получают новые экземпляры PlayerState.
					for (const auto& Pair : Now.PlayerStates)
					{ // Сравниваем ключ нового состояния с любым предыдущим.
						// PlayerState предыдущей карты не переиспользован.
						Test.TestFalse(TEXT("Non-seamless travel replaces PlayerState"), Before->PlayerStates.FindKey(Pair.Value) != nullptr);
					} // Проверили состояния обоих игроков.
					// Сравниваем персонажей и компоненты независимо от смены ID игрока.
					for (const auto& Pair : Now.Characters)
					{ // Проверяем каждый набор нового персонажа.
						// В старом снимке такого набора быть не должно.
						Test.TestFalse(TEXT("Travel replaces Character and its components"), Before->Characters.FindKey(Pair.Value) != nullptr);
					} // Проверили персонажей обоих игроков.
				} // Закончили сравнение объектов двух карт.
				else // После респавна сравниваем снимки одного и того же уровня.
				{ // Респавн не меняет игровые правила и состояние матча.
					// Сверяем UWorld, GameMode и GameState текущей карты.
					Test.TestTrue(TEXT("Respawn keeps UWorld, GameMode and GameState"), Now.World == Before->World
						// Даже серверный GameMode не пересоздаётся.
						&& Now.GameMode == Before->GameMode && Now.GameState == Before->GameState);
					// Проверяем те же ключи на тех же ID для всех контроллеров и PlayerState.
					Test.TestTrue(TEXT("Respawn keeps PlayerControllers and PlayerStates"),
						// OrderIndependentCompareEqual сравнивает пары, независимо от порядка их добавления.
						Now.Controllers.OrderIndependentCompareEqual(Before->Controllers) && Now.PlayerStates.OrderIndependentCompareEqual(Before->PlayerStates));
					// Сверяем отдельно персонажа респавна и второго игрока.
					for (const auto& Pair : Now.Characters)
					{ // Определяем, принадлежат ли снимки респавнившемуся игроку.
						// Ищем старый набор актёра и компонентов по тому же ID.
						const TArray<FObjectKey>& Old = Before->Characters.FindChecked(Pair.Key);
						// Остальные игроки должны сохранить свои объекты.
						if (Pair.Key != RespawnId)
						{ // Этот игрок продолжил играть на своём персонаже.
							// Сверяем все ключи его персонажа и компонентов.
							Test.TestTrue(TEXT("The other player keeps Character and components"), Pair.Value == Old);
						} // Снимки второго игрока проверены.
						else // Для респавнившегося игрока сравниваем каждый новый объект.
						{ // Pawn и все три его компонента должны быть новыми.
							// Совпадение любого ключа было бы переиспользованием соответствующего объекта.
							for (int32 Index = 0; Index < Old.Num(); ++Index)
							{ // Проверяем текущий ключ Character или компонента.
								// Они создаются вместе с новым персонажем.
								Test.TestTrue(TEXT("Respawn creates a new Character and each component"), Pair.Value[Index] != Old[Index]);
							} // Продолжаем до последнего компонента.
						} // Закончили сравнение для этого ID.
					} // Сверили оба набора персонажей.
				} // Закончили сравнивать две фазы.
			} // На первом кадре сравнивать пока не с чем.
			// За пределами фазы входа у каждого мира должен быть снимок того же PIE-контекста.
			Test.TestTrue(TEXT("The PIE context is stable across phases"), Phase == EPhase::Joining || Previous.Contains(View.Instance));
			// Сохраняем текущий снимок для следующей фазы.
			Previous.Add(View.Instance, MoveTemp(Now));
		} // После сравнения остаются только ключи, не сильные ссылки.

		// Сохраняем доступ к экземпляру Automation Test.
		FAutomationTestBase& Test;
		// Редакторский мир сохраняем только для проверки его идентичности.
		FObjectKey EditorWorld;
		// Связываем снимки по стабильному номеру PIE, а не по указателю на мир.
		TMap<int32, FGameplayObjects> Previous;
		// Сценарий начинает с ожидания входа в игру.
		EPhase Phase = EPhase::Joining;
		// Первая фаза получает тот же таймаут, что и остальные фазы.
		double Deadline = FPlatformTime::Seconds() + TimeoutSeconds;
		// Перед респавном выберем одного из двух вошедших игроков.
		int32 RespawnId = INDEX_NONE;
	}; // Заканчиваем сценарий, выполняемый по кадрам.
} // Закрываем служебную область имён.

// Регистрируем тест Gameplay Framework в Unreal Automation.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	// Задаём имя C++-класса, к которому относится RunTest.
	FGameplayFrameworkWorldsTest,
	// По этому пути можно запустить тест из Session Frontend или консоли.
	"AITW_Test.Editor.GameplayFramework.Worlds",
	// Тест запускается в редакторе и относится к проверкам продукта.
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// Настраиваем сеанс PIE, а дальнейшие действия передаём покадровому сценарию.
bool FGameplayFrameworkWorldsTest::RunTest(const FString& Parameters)
{ // В этой функции ещё активен обычный редакторский мир.
	// Тесту нужен свободный редактор, чтобы случайно не остановить чужой PIE.
	if (!TestTrue(TEXT("Editor is available and no play session is active"), GEditor && !GEditor->IsPlaySessionInProgress()))
	{ // Существующая игровая сессия или отсутствие редактора блокирует этот запуск.
		// Завершаем тест до постановки команд в очередь.
		return false;
	} // Можно безопасно подготовить собственный сеанс.

	// Получаем мир редактирования уровня, пока игровые миры ещё не созданы.
	const UWorld* EditorWorld = GEditor->GetEditorWorldContext().World();
	// Сверяем тип и отсутствие запущенных игровых подсистем в редакторском мире.
	if (!TestTrue(TEXT("Editor world has no running GameInstance, GameMode, GameState or PlayerController"),
		// В обычном редакторском мире игровая инициализация не происходила.
		EditorWorld && EditorWorld->WorldType == EWorldType::Editor && !EditorWorld->HasBegunPlay()
		// Gameplay Framework этого теста начнётся только в мирах PIE.
		&& !EditorWorld->GetGameInstance() && !EditorWorld->GetAuthGameMode() && !EditorWorld->GetGameState()
		// В редакторском мире нет вошедшего игрока.
		&& !EditorWorld->GetFirstPlayerController()))
	{ // Если контекст неожиданно оказался игровым, не вмешиваемся в него.
		// Сообщаем об ошибке через результат теста.
		return false;
	} // Исходный редакторский мир проверен.
	// Пишем имя мира, чтобы в логе его можно было отличить от серверной и клиентских копий.
	AddInfo(FString::Printf(TEXT("Editor world before PIE: %s."), *EditorWorld->GetPackage()->GetName()));

	// Проверяем наличие обеих карт движка.
	if (!TestTrue(TEXT("Both engine test maps exist"), FPackageName::DoesPackageExist(StartMap) && FPackageName::DoesPackageExist(TravelMap)))
	{ // Без одной из карт сценарий нельзя проверить целиком.
		// Не запускаем PIE в заведомо неполном сценарии.
		return false;
	} // Пакеты готовы к загрузке.

	// Создаём параметры конкретного запуска, чтобы не менять настройки пользователя.
	ULevelEditorPlaySettings* PlaySettings = NewObject<ULevelEditorPlaySettings>();
	// Режим Play as Client поднимает выделенный сервер без локального игрока.
	PlaySettings->SetPlayNetMode(EPlayNetMode::PIE_Client);
	// Сервер и клиенты будут разными UWorld в одном редакторском процессе.
	PlaySettings->SetRunUnderOneProcess(true);
	// Запрашиваем два клиентских мира в том же редакторском процессе.
	PlaySettings->SetPlayNumberOfClients(PlayerCount);
	// Создаём запрос обычного PIE, а не Simulate In Editor.
	FRequestPlaySessionParams Request;
	// Используем параметры, которые подготовили только для этого теста.
	Request.EditorPlaySettings = PlaySettings;
	// Начальная карта задаётся в запросе. Текущий редакторский уровень остаётся открытым.
	Request.GlobalMapOverride = StartMap;
	// Заменяем GameMode только для игрового сеанса теста.
	Request.GameModeOverride = AGameplayFrameworkTestMode::StaticClass();
	// Тест использует локальные подключения без авторизации в онлайн-сервисе.
	Request.bAllowOnlineSubsystem = false;
	// Ставим запуск в очередь редактора.
	GEditor->RequestPlaySession(Request);
	// Добавляем фазовый сценарий, который подождёт подключения и выполнит проверки.
	ADD_LATENT_AUTOMATION_COMMAND(FGameplayScenario(*this, *EditorWorld));
	// Покадровая команда будет регистрировать успех или ошибки по ходу сеанса.
	return true;
} // Синхронная настройка завершена. Дальше работает PIE.

// Завершаем условие сборки тестов редактора.
#endif
