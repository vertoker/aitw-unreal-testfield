// Защищаем заголовок от повторного включения в один файл компиляции.
#pragma once

// Подключаем UObject, базовый класс для объектов Unreal.
#include "UObject/Object.h"
// Подключаем TObjectPtr, обёртку для ссылки на UObject.
#include "UObject/ObjectPtr.h"
// Подключаем TSoftObjectPtr для ссылки по пути с возможностью загрузки.
#include "UObject/SoftObjectPtr.h"
// Подключаем TWeakObjectPtr для наблюдения за объектом без продления его жизни.
#include "UObject/WeakObjectPtrTemplates.h"
// Подключаем код от Unreal Header Tool. Этот include должен идти последним.
#include "ObjectModelProbe.generated.h"

// Сообщаем Unreal Header Tool, что класс участвует в reflection.
UCLASS()
// Объявляем тестовый тип UObject. final запрещает наследоваться от этого класса.
class UObjectModelProbe final : public UObject
{ // Открываем определение тестового класса.
	// Вставляем объявления, сгенерированные Unreal Header Tool.
	GENERATED_BODY()

// Открываем доступ к полям для чтения и записи из тестов.
public:
	// Регистрируем поле для reflection и стандартной сериализации пакета.
	UPROPERTY()
	// Задаём исходное значение 11. Тест проверит сохранение изменённого значения.
	int32 SavedValue = 11;

	// Регистрируем поле для reflection. Флаг Transient исключает его из сохранения пакета.
	UPROPERTY(Transient)
	// Задаём значение 22, которое увидим после повторной загрузки.
	int32 TransientValue = 22;

	// Обычное поле C++ с начальным значением 33. Сериализация UObject его пропускает.
	int32 PlainValue = 33;

	// Instanced помечает ссылку на вложенный экземпляр, который сохраняется вместе с объектом.
	UPROPERTY(Instanced)
	// Пока объект с этим полем достижим для GC, ссылка удерживает дочерний объект.
	TObjectPtr<UObjectModelProbe> StrongReference;

	// Делаем слабую ссылку доступной системе reflection и сериализации пакета.
	UPROPERTY()
	// Ссылка позволяет проверять, жив ли объект, без удержания его при GC.
	TWeakObjectPtr<UObjectModelProbe> WeakReference;

	// Делаем мягкую ссылку доступной системе reflection и сериализации пакета.
	UPROPERTY()
	// Ссылка хранит путь к цели. GC может собрать цель, пока путь остаётся в поле.
	TSoftObjectPtr<UObjectModelProbe> SoftReference;

	// TObjectPtr без UPROPERTY. В этом классе GC не видит такую ссылку.
	TObjectPtr<UObjectModelProbe> UnreflectedReference;
}; // Завершаем определение тестового класса.
