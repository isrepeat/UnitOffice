# Форма PersonalEventsBuilder

[EventModeCatalog](../../Sources/PersonalEventsBuilder.Core/Modes/EventModeCatalog.cpp) задаёт группы полей для каждого режима. [FormComposition](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Composition/FormComposition.p.h) определяет основную строку, кнопки и расположение дополнительных групп.

В [описании полей](../../Sources/PersonalEventsBuilder.Core/Definitions/Personnel.p.h) указываются регион, ключ подписи и при необходимости режим чтения. Каждый экземпляр поля хранит собственный текст. WinRT читает и изменяет его через `GetValue()` и `SetValue()`.

[EventBuilder](../../Sources/PersonalEventsBuilder.Core/EventBuilder.cpp) хранит общие значения по `RegionId` для групп из `persistentGroups`. При выборе режима обе раскладки создаются заново. Отсутствующие поля сохраняют значения в словаре, очищенные поля сохраняют пустую строку. Дополнительные документы удаляются, предусмотренные режимом расширенные строки появляются пустыми. Номер документа в основной строке сохраняется. При смене режима таблица кандидатов создаётся заново. В Debug по умолчанию загружается [тестовая выборка](GridComposition.md#обновление-отображаемой-таблицы). `Workspace::UpdateCandidates` заполняет её и пересчитывает раскладку. `Workspace::AddDocument()` создаёт отдельную группу полей для каждого дополнительного документа.

## Проверка

[Тест формы](../../Tests/PersonalEventsBuilder/FormLayout.cpp) проверяет расположение полей во всех режимах, добавление документа и сохранение значений, геометрию таблицы и проверку числа строк.

После сборки Debug x64 из корня репозитория в x64 Native Tools Command Prompt выполните

```cmd
cl /EHsc /std:c++20 /utf-8 /MDd /I Includes\PersonalEventsBuilder.Core /I Includes\Excel.Core ^
  /I Includes\DataTransfer.Core /I Includes\Reflaction.Core ^
  /Fo!artifacts\FormLayoutTest.obj /Fe!artifacts\FormLayoutTest.exe Tests\PersonalEventsBuilder\FormLayout.cpp ^
  !artifacts\projects\x64\msbuild\UnitOffice.PersonalEventsBuilder.Core.Static\Debug\bin\UnitOffice.PersonalEventsBuilder.Core.Static.lib
!artifacts\FormLayoutTest.exe
```