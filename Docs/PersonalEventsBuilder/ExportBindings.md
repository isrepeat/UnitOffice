# Привязки PersonalEventsBuilder

> Историческое описание интеграции в `ba60230`. В `LastRefact` форма работает отдельно от движков привязок и шаблонов.

[Reflaction.Core](../Reflaction.Core.md) предоставляет пути к членам C++ и именованные схемы. Каждый потребитель задаёт свои правила работы с моделью.

## Форма и кандидаты

[Форма](FormFields.md) использует типизированный путь. Например, путь к ФИО рапортующего составляется из пути к автору и указателя на член.

```cpp
namespace refl = unitoffice::reflaction::core;

constexpr refl::Path report{ &model::EventDraft::report };
constexpr auto author = report / &model::Report::author;
constexpr auto name = author / &model::Person::fullName;
```

Правила поиска и подстановки принадлежат описанию формы. При ручном изменении склоняемого текста `DeclinableText::SetText` сбрасывает устаревшие формы.

## Справочники

Схемы [личного состава](../../Sources/PersonalEventsBuilder.Core/Definitions/Personnel.p.h) и [учреждений](../../Sources/PersonalEventsBuilder.Core/Definitions/Hospitals.p.h) сопоставляют колонки ШПО и Установи.xlsx со свойствами `Person` и `Hospital`. [CandidateSource](../../Sources/PersonalEventsBuilder.Core/Candidates/CandidateSource.p.h) читает найденные строки через `IndexedProjection`. [DeclensionLookup](../../Sources/PersonalEventsBuilder.Core/DataSources/DeclensionLookup.p.h) добавляет формы ФИО по ИПН, звания по именительному падежу и должности по коду. Подробнее см. [поиск кандидатов](FormFields.md#поиск-кандидатов).

## Предпросмотр

[EventWordPreview](../../Sources/PersonalEventsBuilder.Core/EventWordPreview.p.cpp) задаёт имена полей DSL. Например, `refl::defaultField(L"nominative", &model::DeclinableText::nominative)` позволяет читать `[hospital.name]` как строку. Для `[hospital.name.genitive]` модель возвращает родительный падеж или именительный с предупреждением при отсутствии формы.

[TemplateCompiler](../../Includes/Templates.Core/UnitOffice/Templates.Core/TemplateCompiler.h) разрешает строки через `Resolve<std::wstring>`, коллекции через `ResolveCollection`, а объекты для фрагментов через `VisitPath`. Ошибка привязки содержит код и путь. Метод `SegmentName()` возвращает проблемный сегмент.

## Проверка

[Тест](../../Tests/PersonalEventsBuilder/Bindings.cpp) использует снимок в памяти. После сборки решения Debug x64 запустите из корня UnitOffice в x64 Native Tools Command Prompt с отключённым отложенным раскрытием переменных.

```cmd
set "UDK_DIAGNOSTIC=%USERPROFILE%\.nuget\packages\universaldevkit.diagnostic\0.1.2\binaries\Dynamic\Debug"
set "PATH=%UDK_DIAGNOSTIC%;%PATH%"
cl /EHsc /std:c++20 /utf-8 /MDd /I Includes\Reflaction.Core /I Includes\Templates.Core /I Includes\Localization.Core /I Includes\PersonalEventsBuilder.Core /I Includes\Excel.Core ^
  /Fo!artifacts\BindingsTest.obj /Fe!artifacts\BindingsTest.exe Tests\PersonalEventsBuilder\Bindings.cpp ^
  !artifacts\projects\x64\msbuild\UnitOffice.PersonalEventsBuilder.Core.Static\Debug\bin\UnitOffice.PersonalEventsBuilder.Core.Static.lib ^
  !artifacts\projects\x64\msbuild\UnitOffice.Localization.Core.Static\Debug\bin\UnitOffice.Localization.Core.Static.lib ^
  !artifacts\projects\x64\msbuild\UnitOffice.Templates.Core.Static\Debug\bin\UnitOffice.Templates.Core.Static.lib ^
  !artifacts\projects\x64\msbuild\UnitOffice.Excel.Core.Static\Debug\bin\UnitOffice.Excel.Core.Static.lib ole32.lib oleaut32.lib uuid.lib ^
  "%UDK_DIAGNOSTIC%\universaldevkit_diagnostic_dynamicd.lib"
!artifacts\BindingsTest.exe
```

Для дополнительной проверки реальных книг передайте `BindingsTest.exe` полный путь к `ШПО.xlsx`. Рядом должна лежать `Установи.xlsx`. Тест выводит количество найденных форм для первых 50 результатов каждого запроса.

Проверка включает [текстовый предпросмотр](Templates.md) на снимке подтверждённого черновика.