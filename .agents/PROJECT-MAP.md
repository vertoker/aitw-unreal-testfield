# AITW_Test

Песочница для экспериментов с Unreal Engine 5.9 на Windows.

| Где смотреть | Что там |
| --- | --- |
| [`AITW_Test.uproject`](../AITW_Test.uproject) | Версия UE, модули, плагины. |
| [`Source/`](../Source/) | Runtime-модуль `AITW_Test` и цели `AITW_Test` (Game), `AITW_TestEditor` (Editor). Editor-модуль `AITW_TestEditor` содержит пример `UEditorSubsystem` для стенда на `MainLevel`. |
| [`Config/`](../Config/) | Проектные `Default*.ini`. В `DefaultEngine.ini` карты запуска игры и редактора указывают на `/Game/AITW_Test/MainLevel`. |
| [`Content/`](../Content/) | Основная карта `/Game/AITW_Test/MainLevel`. Её внешние пакеты лежат в `__ExternalActors__/AITW_Test/MainLevel` и `__ExternalObjects__/AITW_Test/MainLevel`. |
| `Saved/Logs/` | Логи редактора и запуска. `Saved/`, `Intermediate/`, `Binaries/` и `DerivedDataCache/` — локальные результаты работы движка. |
| [`.codex/config.toml`](../.codex/config.toml) | Официальный Unreal MCP для Codex, `http://127.0.0.1:8000/mcp`. |

## Рабочие договорённости

- Blueprint, карты и остальные ассеты можно свободно читать, создавать и менять в рамках задачи. О крупных изменениях сообщай с указанием карт, пакетов и результата. Например, при перестройке уровня, массовом переименовании или изменении публичного интерфейса Blueprint.
- Для нового проектного контента используй `Content/AITW_Test/<Feature>/<Category>/`, например `Content/AITW_Test/Interaction/Blueprints/`. Создавай категории по мере необходимости. Правила имён и работы со ссылками описаны в [инструкции редактора](UNREAL-EDITOR.md).
- Git LFS для `.umap`, `.uasset` и других бинарных исходников задан в [`.gitattributes`](../.gitattributes). Если Unreal получает текстовые LFS-указатели вместо пакетов, проверь `git lfs status` и загрузи нужное содержимое.

## Сборка Editor на Windows

Запусти из корня проекта. `$EngineRoot` — каталог установленной UE 5.9, содержащий `Engine/`.

```powershell
$Project = (Resolve-Path 'AITW_Test.uproject').Path
& (Join-Path $EngineRoot 'Engine/Build/BatchFiles/Build.bat') AITW_TestEditor Win64 Development "-Project=$Project" -WaitMutex
```

Для полной сборки закрой редактор после сохранения нужной работы. В этой песочнице проверяй изменение на карте задачи через PIE или запускай подходящий существующий Automation Test. См. [разработку и проверку](DEVELOPMENT.md).
