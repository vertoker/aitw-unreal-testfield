# Unreal Editor и MCP

## Выбор инструмента

- Исходники и конфиги читай и правь обычными файловыми инструментами. Для классов ассетов, зависимостей и состояния мира используй Asset Registry, Reference Viewer и инструменты Unreal MCP.
- Для правки бинарных пакетов используй штатный инструмент MCP, Content Browser, соответствующий редактор или поддерживаемый Unreal Python API. Выбирай способ по возможностям версии движка и нужному типу ассета. Если подходящего доступа к редактору нет, зафиксируй, какую часть работы это блокирует.
- Для Blueprint проверь родительский класс, используемые компоненты и defaults. Для карты уточни путь уровня и мир Editor или PIE. Изменения, которые должны пережить PIE, вноси в мир редактора.

## Контент

- Группируй новый контент сначала по фиче, внутри — по нужным категориям, например `Blueprints`, `Materials`, `Meshes`, `Maps`. Общие ассеты помещай в общий каталог проекта, если ими действительно пользуются несколько фич.
- Для новых имён используй `<TypePrefix>_<Name>[_<Descriptor>][_<Variant>]`, например `BP_Door`, `SM_Door`, `MI_Door_Oak`, `T_Door_BaseColor`. При наличии локального соглашения следуй ему.
- Переименовывай и перемещай пакеты через редактор. Проверь ссылки, включая строки и soft references, и исправляй redirectors в затронутом каталоге после проверки потребителей.
- Сохраняй только относящиеся к задаче пакеты. Для World Partition и One File Per Actor учитывай внешние пакеты акторов и объектов при проверке списка изменений Git.

Справочники по контенту — [Epic Asset Folder Structure](https://dev.epicgames.com/documentation/unreal-engine/assets-folder-structure-in-unreal-engine), [Unreal Directive Folder Structure](https://unrealdirective.com/resources/project-standards/folder-structure/), [префиксы ассетов](https://unrealdirective.com/resources/project-standards/asset-naming/), [Redirectors](https://dev.epicgames.com/documentation/unreal-engine/asset-redirectors-in-unreal-engine), [One File Per Actor](https://dev.epicgames.com/documentation/unreal-engine/one-file-per-actor-in-unreal-engine).

## Подключение Unreal MCP

1. Открой нужный `.uproject`. Проверь плагин **Unreal MCP** (`ModelContextProtocol`) и нужные toolsets в **Edit → Plugins**. **All Toolsets** подключает набор инструментов Epic.
2. Проверь **Editor Preferences → Agentic Workflows → Model Context Protocol**. В UE 5.9 сервер автоматически слушает `http://127.0.0.1:8000/mcp` при настройках по умолчанию. При выключенном автозапуске используй `ModelContextProtocol.StartServer` в консоли редактора. Если открыто несколько проектов, укажи экземплярам разные порты и проверь, куда ведёт конфигурация клиента.
3. Запусти новую сессию Codex из доверенного корня проекта. `codex mcp get unreal-mcp` показывает настройку, а `/mcp` в интерактивном Codex показывает доступные инструменты. В другом MCP-клиенте укажи тот же локальный URL как Streamable HTTP.
4. При включённом Tool Search начни с `list_toolsets` и открой схемы нужных действий через `describe_toolsets` или `describe_tools`. Для проверки соединения запроси список toolsets или другое чтение состояния редактора. Перед записью подтверди, что сервер обслуживает нужный проект и мир.

Справочники по подключению — [Unreal MCP](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor) и [MCP в Codex](https://learn.chatgpt.com/docs/extend/mcp).
