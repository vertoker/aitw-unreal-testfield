// Компилируем тесты только для редактора со включёнными тестами разработки.
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

// Подключаем тестовый UObject с полями и ссылками для экспериментов.
#include "ObjectModelProbe.h"
// Подключаем IFileManager для создания каталога и удаления временных файлов.
#include "HAL/FileManager.h"
// Подключаем регистрацию тестов и методы проверок Unreal Automation.
#include "Misc/AutomationTest.h"
// Подключаем FGuid для уникального имени пакета при каждом запуске.
#include "Misc/Guid.h"
// Подключаем FPackageName для сопоставления имени пакета с каталогом на диске.
#include "Misc/PackageName.h"
// Подключаем FPaths для построения путей внутри Saved.
#include "Misc/Paths.h"
// Подключаем ON_SCOPE_EXIT для очистки при выходе из области видимости.
#include "Misc/ScopeExit.h"
// Подключаем UClass и GetDefault для доступа к классу и CDO.
#include "UObject/Class.h"
// Подключаем CollectGarbage и флаги, по которым редактор удерживает объекты при GC.
#include "UObject/GarbageCollection.h"
// Подключаем ResetLoaders для отсоединения загрузчиков пакета.
#include "UObject/Linker.h"
// Подключаем UPackage для работы с пакетом и его сохранения.
#include "UObject/Package.h"
// Подключаем FSavePackageArgs для параметров сохранения.
#include "UObject/SavePackage.h"
// Подключаем TStrongObjectPtr для удержания UObject из обычного C++-кода.
#include "UObject/StrongObjectPtr.h"
// Подключаем FProperty и FIntProperty для работы с метаданными полей.
#include "UObject/UnrealType.h"

// Регистрируем первый тест в Unreal Automation.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	// Задаём имя C++-класса, реализация которого находится ниже.
	FObjectModelLifetimeTest,
	// Задаём путь теста, по которому его можно найти и запустить.
	"AITW_Test.Editor.ObjectModel.ReflectionAndLifetime",
	// Ограничиваем запуск редактором и относим тест к проверкам продукта.
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// Automation вызывает этот метод для проверки reflection и времени жизни.
bool FObjectModelLifetimeTest::RunTest(const FString& Parameters)
{ // Начинаем тест. Параметры запуска в этом сценарии не нужны.
	// Создаём экземпляр через NewObject и удерживаем его от GC внешней сильной ссылкой.
	TStrongObjectPtr<UObjectModelProbe> Holder(NewObject<UObjectModelProbe>());
	// Получаем UClass, которым движок описывает фактический тип экземпляра.
	const UClass* Class = Holder->GetClass();
	// Берём CDO (Class Default Object), в котором класс хранит значения по умолчанию.
	const UObjectModelProbe* CDO = Class->GetDefaultObject<UObjectModelProbe>();
	// Проверяем, что класс экземпляра совпадает с зарегистрированным классом тестового типа.
	TestTrue(TEXT("The instance reports its registered UClass"), Class == UObjectModelProbe::StaticClass());
	// Проверяем, что объект, описывающий наш тип, сам является экземпляром UClass.
	TestTrue(TEXT("The native class object is itself an instance of UClass"), Class->GetClass() == UClass::StaticClass());
	// Проверяем, что у класса есть отдельный CDO того же типа.
	TestTrue(TEXT("UClass supplies a separate CDO of the same type"),
		// Сверяем, что CDO отличается от экземпляра и оба способа получения CDO дают тот же адрес.
		CDO != Holder.Get() && CDO == GetDefault<UObjectModelProbe>()
		// Сверяем класс CDO и наличие флага RF_ClassDefaultObject.
		&& CDO->GetClass() == Class && CDO->HasAnyFlags(RF_ClassDefaultObject));
	// Проверяем, что новый экземпляр начинает с того же SavedValue, что и CDO.
	TestEqual(TEXT("NewObject starts with the class default"), Holder->SavedValue, CDO->SavedValue);

	// Ищем метаданные SavedValue как целочисленного свойства.
	const FIntProperty* SavedProperty = FindFProperty<FIntProperty>(
		// Передаём класс для поиска. Макрос проверяет, что член C++ с таким именем существует.
		Class, GET_MEMBER_NAME_CHECKED(UObjectModelProbe, SavedValue));
	// Проверяем результат поиска перед обращением к FIntProperty.
	if (TestNotNull(TEXT("Reflection finds the saved integer"), SavedProperty))
	{ // Входим в блок, если свойство найдено.
		// Записываем 101 прямо в поле экземпляра через метаданные свойства.
		SavedProperty->SetPropertyValue_InContainer(Holder.Get(), 101);
		// Читаем поле обычным доступом C++ и проверяем результат записи.
		TestEqual(TEXT("A reflection write changes the instance"), Holder->SavedValue, 101);
		// Проверяем, что запись в экземпляр оставила значение в CDO равным 11.
		TestEqual(TEXT("The CDO retains the default"), CDO->SavedValue, 11);
	} // Завершаем блок проверки записи через reflection.

	// Ищем транзиентное поле как целочисленное свойство.
	const FIntProperty* TransientProperty = FindFProperty<FIntProperty>(
		// Передаём UClass и проверенное компилятором имя TransientValue.
		Class, GET_MEMBER_NAME_CHECKED(UObjectModelProbe, TransientValue));
	// Проверяем, что TransientValue видно через reflection.
	TestTrue(TEXT("A transient field is reflected and has CPF_Transient"),
		// Сначала проверяем указатель, затем ищем флаг CPF_Transient у свойства.
		TransientProperty && TransientProperty->HasAnyPropertyFlags(CPF_Transient));
	// Проверяем, что для обычного поля C++ метаданные FProperty отсутствуют.
	TestNull(TEXT("A plain C++ field has no FProperty"), FindFProperty<FProperty>(
		// Запрашиваем PlainValue по имени в том же классе.
		Class, GET_MEMBER_NAME_CHECKED(UObjectModelProbe, PlainValue)));
	// Пишем в лог пути экземпляра, UClass и CDO, а также значения для сравнения.
	AddInfo(FString::Printf(TEXT("Instance %s, UClass %s, CDO %s. SavedValue: instance=%d, CDO=%d."),
		// Подставляем три пути в параметры %s и два значения SavedValue в параметры %d.
		*Holder->GetPathName(), *Class->GetPathName(), *CDO->GetPathName(), Holder->SavedValue, CDO->SavedValue));

	// Создаём Child с Holder в качестве Outer. Имя ребёнка входит в полный путь.
	UObjectModelProbe* Child = NewObject<UObjectModelProbe>(Holder.Get(), TEXT("Child"));
	// Добавляем сильную ссылку, которую GC видит через UPROPERTY.
	Holder->StrongReference = Child;
	// Добавляем слабую ссылку, чтобы после GC проверить, жив ли тот же ребёнок.
	Holder->WeakReference = Child;
	// Добавляем мягкую ссылку, чтобы отслеживать путь к тому же ребёнку.
	Holder->SoftReference = Child;
	// Создаём второго ребёнка. Ссылка хранится в TObjectPtr без UPROPERTY.
	Holder->UnreflectedReference = NewObject<UObjectModelProbe>(Holder.Get(), TEXT("UnreflectedChild"));
	// Запоминаем слабую ссылку на второго ребёнка для безопасной проверки после GC.
	const TWeakObjectPtr<UObjectModelProbe> UnreflectedChild = Holder->UnreflectedReference.Get();
	// Создаём третьего ребёнка. Кроме Outer, есть лишь слабая ссылка для наблюдения.
	const TWeakObjectPtr<UObjectModelProbe> OuterOnlyChild = NewObject<UObjectModelProbe>(Holder.Get(), TEXT("OuterOnlyChild"));
	// Запоминаем слабую ссылку на Holder, чтобы проверить его после сброса сильной.
	const TWeakObjectPtr<UObjectModelProbe> HolderObserver = Holder.Get();
	// Копируем путь к первому ребёнку для сравнения после GC.
	const FSoftObjectPath ChildPath = Holder->SoftReference.ToSoftObjectPath();
	// Проверяем, что Outer участвует в иерархии имён объекта.
	TestTrue(TEXT("Outer gives the child its name hierarchy"),
		// Сверяем Outer с Holder и строку мягкого пути с полным именем Child.
		Child->GetOuter() == Holder.Get() && ChildPath.ToString() == Child->GetPathName());

	// Запускаем полный GC. KEEPFLAGS указывает, какие объекты редактора удерживать.
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);
	// Проверяем через слабую ссылку, что сильное поле удержало первого ребёнка.
	TestTrue(TEXT("The reachable holder's reflected strong reference keeps the child alive"), Holder->WeakReference.IsValid());
	// Проверяем, что мягкая ссылка пока разрешается в живого ребёнка.
	TestTrue(TEXT("The soft reference resolves while the child is alive"), Holder->SoftReference.IsValid());
	// Проверяем, что наличие живого Outer само по себе не удержало третьего ребёнка.
	TestFalse(TEXT("A reachable Outer alone does not keep its child alive"), OuterOnlyChild.IsValid());
	// Проверяем, что поле без UPROPERTY не удержало второго ребёнка.
	TestFalse(TEXT("An unreflected TObjectPtr does not keep its child alive"), UnreflectedChild.IsValid());
	// После GC значение поля может указывать на уже собранный объект.
	// Очищаем поле, не читая и не разыменовывая старое значение.
	Holder->UnreflectedReference = nullptr;

	// Убираем отражённую сильную ссылку с первого ребёнка.
	Holder->StrongReference = nullptr;
	// Запускаем GC ещё раз, чтобы пересчитать достижимость после удаления ссылки.
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);
	// Проверяем, что слабая ссылка потеряла цель после того, как GC собрал ребёнка.
	TestFalse(TEXT("The child is collected with only Outer, weak and soft links"), Holder->WeakReference.IsValid());
	// Проверяем состояние мягкой ссылки после сборки её цели.
	TestTrue(TEXT("The soft reference retains the path after collection"),
		// IsPending означает, что путь задан, но ссылка пока не разрешается. Сверяем путь с копией.
		Holder->SoftReference.IsPending() && Holder->SoftReference.ToSoftObjectPath() == ChildPath);
	// Фиксируем в логе состояние обеих ссылок после очистки сильного поля.
	AddInfo(FString::Printf(TEXT("After clearing StrongReference: weak valid=%d, soft pending=%d, path=%s."),
		// Передаём в лог валидность слабой ссылки, состояние мягкой и исходный путь.
		Holder->WeakReference.IsValid(), Holder->SoftReference.IsPending(), *ChildPath.ToString()));

	// Сбрасываем внешнюю сильную ссылку, которая удерживала Holder.
	Holder.Reset();
	// Запускаем полный GC, чтобы проверить судьбу самого Holder.
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);
	// По слабой ссылке убеждаемся, что Holder тоже собран.
	TestFalse(TEXT("Releasing the external strong pointer lets GC collect the holder"), HolderObserver.IsValid());
	// Возвращаем успех, если проверки не записали ошибок.
	return !HasAnyErrors();
} // Завершаем тест reflection и времени жизни.

// Регистрируем второй тест в Unreal Automation.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	// Задаём имя C++-класса теста сохранения и загрузки.
	FObjectModelPackageTest,
	// Задаём путь этого теста в той же группе ObjectModel.
	"AITW_Test.Editor.ObjectModel.PackageRoundTrip",
	// Этот тест также запускается в редакторе и входит в проверки продукта.
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// Automation вызывает этот метод для сохранения пакета, выгрузки и загрузки с диска.
bool FObjectModelPackageTest::RunTest(const FString& Parameters)
{ // Начинаем тест сериализации пакета.
	// Создаём уникальный ID запуска. Формат Digits исключает дефисы и скобки в имени.
	const FString RunId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	// Включаем ID в виртуальный корень пакетов Unreal.
	const FString MountRoot = FString::Printf(TEXT("/ObjectModelTest_%s/"), *RunId);
	// Выбираем отдельный каталог Saved/Automation/ObjectModel для этого запуска.
	const FString Directory = FPaths::ProjectSavedDir() / TEXT("Automation/ObjectModel") / RunId / TEXT("");
	// Составляем полное виртуальное имя пакета без расширения.
	const FString PackageName = MountRoot + TEXT("Probe");
	// Строим физический путь к файлу пакета на диске.
	const FString Filename = Directory / TEXT("Probe.uasset");

	// Берём глобальный файловый менеджер движка.
	IFileManager& Files = IFileManager::Get();
	// Создаём каталог. Второй аргумент true разрешает создать отсутствующие родительские каталоги.
	if (!TestTrue(TEXT("Create an isolated directory for the package"), Files.MakeDirectory(*Directory, true)))
	{ // Входим в ветку ошибки, если каталог создать не удалось.
		// Останавливаем тест, поскольку сохранять пакет некуда.
		return false;
	} // Завершаем ветку ошибки создания каталога.
	// Монтируем виртуальный корень на каталог, чтобы движок нашёл файл по имени пакета.
	const auto MountPoint = FPackageName::RegisterMountPoint(MountRoot, Directory);
	// Регистрируем очистку. Она выполнится и при досрочном return после этой строки.
	ON_SCOPE_EXIT
	{ // Открываем блок отложенной очистки.
		// Ищем пакет в памяти на момент выхода из функции.
		if (UPackage* LoadedPackage = FindPackage(nullptr, *PackageName))
		{ // Входим в блок, если пакет ещё загружен.
			// Отсоединяем загрузчики пакета, чтобы освободить связанные с ним файлы.
			ResetLoaders(LoadedPackage);
			// Собираем недостижимые объекты, оставшиеся после работы с пакетом.
			CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);
		} // Завершаем очистку пакета в памяти.
		// Снимаем временное сопоставление виртуального корня с каталогом.
		FPackageName::UnRegisterMountPoint(MountPoint);
		// Удаляем файл пакета и записываем ошибку теста при неудаче.
		TestTrue(TEXT("Remove the temporary package"), Files.Delete(*Filename));
		// Удаляем пустой каталог запуска и проверяем результат.
		TestTrue(TEXT("Remove the temporary directory"), Files.DeleteDirectory(*Directory));
	}; // Завершаем блок отложенной очистки.

	// Создаём в памяти UPackage с подготовленным виртуальным именем.
	UPackage* Package = CreatePackage(*PackageName);
	// Создаём в пакете публичный объект Probe. Пакет становится его Outer.
	UObjectModelProbe* Probe = NewObject<UObjectModelProbe>(Package, TEXT("Probe"), RF_Public);
	// Меняем сохраняемое поле с 11 на 101.
	Probe->SavedValue = 101;
	// Меняем TransientValue с 22 на 202, чтобы проверить судьбу изменения при загрузке.
	Probe->TransientValue = 202;
	// Меняем обычное поле C++ с 33 на 303 для той же проверки.
	Probe->PlainValue = 303;
	// Создаём Child с Probe в роли Outer и записываем его в сильное отражённое поле.
	Probe->StrongReference = NewObject<UObjectModelProbe>(Probe, TEXT("Child"));
	// Задаём ребёнку своё значение, чтобы при загрузке проверить и его данные.
	Probe->StrongReference->SavedValue = 404;
	// Направляем слабое сериализуемое поле на того же ребёнка.
	Probe->WeakReference = Probe->StrongReference.Get();
	// Направляем мягкое сериализуемое поле на того же ребёнка, чтобы сохранить его путь.
	Probe->SoftReference = Probe->StrongReference.Get();
	// Копируем путь дочернего объекта для сравнения после загрузки.
	const FSoftObjectPath ChildPath = Probe->SoftReference.ToSoftObjectPath();
	// Наблюдаем за исходным Probe через слабую ссылку, чтобы проверить его выгрузку.
	const TWeakObjectPtr<UObjectModelProbe> Original = Probe;
	// Так же наблюдаем за исходным Child, не продлевая его жизнь.
	const TWeakObjectPtr<UObjectModelProbe> OriginalChild = Probe->StrongReference.Get();
	// Запоминаем путь к самому Probe в мягкой ссылке, через которую потом загрузим его.
	TSoftObjectPtr<UObjectModelProbe> DiskReference(Probe);

	// Используем стандартные параметры сохранения пакета.
	const FSavePackageArgs SaveArgs;
	// Сохраняем Probe и его вложенный экспорт в .uasset и проверяем результат.
	if (!TestTrue(TEXT("Save the probe and child to a package"), UPackage::SavePackage(Package, Probe, *Filename, SaveArgs)))
	{ // Входим в ветку ошибки, если пакет не сохранился.
		// Останавливаем тест до загрузки. Отложенная очистка удалит временные файлы.
		return false;
	} // Завершаем ветку ошибки сохранения.
	// Записываем в лог путь файла и значения до выгрузки.
	AddInfo(FString::Printf(TEXT("Saved %s with values %d/%d/%d and child value %d."),
		// Передаём три значения экземпляра Probe и записанное значение его ребёнка.
		*Filename, Probe->SavedValue, Probe->TransientValue, Probe->PlainValue, Probe->StrongReference->SavedValue));

	// Выгружаем оригиналы, чтобы последующая загрузка действительно прочитала файл с диска.
	// Отсоединяем загрузчики текущего пакета.
	ResetLoaders(Package);
	// Запускаем GC, чтобы собрать исходные Probe, Child и их пакет.
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);
	// Проверяем, что исходные объекты и пакет исчезли из памяти.
	if (!TestTrue(TEXT("Both original instances and their package have left memory"),
			// Обе слабые ссылки должны стать невалидными, а поиск пакета должен вернуть nullptr.
			!Original.IsValid() && !OriginalChild.IsValid() && !FindPackage(nullptr, *PackageName))
		// Дополнительно проверяем, что мягкая ссылка пока хранит только неразрешённый путь.
		|| !TestTrue(TEXT("The soft path is pending before loading"), DiskReference.IsPending()))
	{ // Входим в ветку ошибки, если одна из этих проверок не прошла.
		// Прерываем тест, поскольку иначе загрузка могла бы вернуть старый объект.
		return false;
	} // Завершаем ветку ошибки выгрузки.

	// Синхронно загружаем Probe по мягкому пути из временного файла.
	const UObjectModelProbe* Loaded = DiskReference.LoadSynchronous();
	// Проверяем, что загрузка вернула живой экземпляр.
	if (!TestNotNull(TEXT("The soft path reloads the probe from disk"), Loaded))
	{ // Входим в ветку ошибки, если Loaded равен nullptr.
		// Останавливаем тест, чтобы не обращаться к полям отсутствующего объекта.
		return false;
	} // Завершаем ветку ошибки загрузки.

	// Получаем CDO тестового класса для сравнения значений по умолчанию.
	const UObjectModelProbe* CDO = GetDefault<UObjectModelProbe>();
	// Проверяем, что обычное UPROPERTY восстановилось со значением 101.
	TestEqual(TEXT("The normal UPROPERTY reloads its changed value"), Loaded->SavedValue, 101);
	// Проверяем, что TransientValue снова равен значению по умолчанию 22.
	TestEqual(TEXT("The transient UPROPERTY reloads with its default"), Loaded->TransientValue, CDO->TransientValue);
	// Проверяем, что обычное поле C++ снова получило значение своего инициализатора 33.
	TestEqual(TEXT("The plain C++ field reloads with its initializer"), Loaded->PlainValue, CDO->PlainValue);
	// Сравниваем мягкий путь из загруженного поля с путём до сохранения.
	TestEqual(TEXT("The soft UPROPERTY restores the saved path"), Loaded->SoftReference.ToSoftObjectPath(), ChildPath);
	// Получаем загруженного ребёнка через сильную ссылку в поле.
	if (const UObjectModelProbe* LoadedChild = Loaded->StrongReference.Get();
		// Проверяем, что экспорт ребёнка восстановился и указатель пригоден для чтения.
		TestNotNull(TEXT("The strong UPROPERTY restores the exported child"), LoadedChild))
	{ // Входим в блок проверок дочернего объекта, если указатель получен.
		// Проверяем, что Outer загруженного ребёнка указывает на загруженный Probe.
		TestTrue(TEXT("The child's Outer is the reloaded probe"), LoadedChild->GetOuter() == Loaded);
		// Проверяем, что собственное поле ребёнка восстановилось со значением 404.
		TestEqual(TEXT("The child's UPROPERTY reloads its changed value"), LoadedChild->SavedValue, 404);
		// Проверяем, что слабое поле разрешилось в уже загруженный Child.
		TestTrue(TEXT("The weak UPROPERTY resolves to the same exported child"), Loaded->WeakReference.Get() == LoadedChild);
		// Проверяем, что мягкое поле по своему пути нашло тот же Child.
		TestTrue(TEXT("The soft UPROPERTY resolves to the same exported child"), Loaded->SoftReference.Get() == LoadedChild);
		// Записываем фактические значения после загрузки в лог теста.
		AddInfo(FString::Printf(TEXT("Reloaded values: SavedValue=%d, TransientValue=%d, PlainValue=%d, child SavedValue=%d."),
			// Передаём три поля Probe и значение поля ребёнка.
			Loaded->SavedValue, Loaded->TransientValue, Loaded->PlainValue, LoadedChild->SavedValue));
	} // Завершаем проверки дочернего объекта.
	// Возвращаем успех, если проверки не записали ошибок.
	return !HasAnyErrors();
} // Завершаем тест сериализации. При выходе сработает отложенная очистка.

// Закрываем условие сборки тестов для редактора.
#endif
