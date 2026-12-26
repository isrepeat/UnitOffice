# Форма PersonalEventsBuilder

[EventModeCatalog](../../Sources/PersonalEventsBuilder.Core/Modes/EventModeCatalog.cpp) задаёт группы полей для каждого режима. [FormComposition](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Composition/FormComposition.p.h) определяет основную строку, кнопки и расположение дополнительных групп.

В [описании полей](../../Sources/PersonalEventsBuilder.Core/Definitions/Personnel.p.h) указываются регион, ключ подписи и при необходимости режим чтения. Каждый экземпляр поля хранит собственный текст. WinRT читает и изменяет его через `GetValue()` и `SetValue()`.

[EventBuilder](../../Sources/PersonalEventsBuilder.Core/EventBuilder.cpp) хранит общие значения по `RegionId` для групп из `persistentGroups`. При выборе режима обе раскладки создаются заново. Отсутствующие поля сохраняют значения в словаре, очищенные поля сохраняют пустую строку. Дополнительные документы удаляются, предусмотренные режимом расширенные строки появляются пустыми. Номер документа в основной строке сохраняется. При смене режима таблица кандидатов создаётся заново. Смена режима сама по себе не запускает поиск. `Workspace::UpdateCandidates` заполняет её и пересчитывает раскладку. `Workspace::AddDocument()` создаёт отдельную группу полей для каждого дополнительного документа.

## Поиск кандидатов

При первом открытии страницы приложение асинхронно загружает лист `ОС$` книги `ШПО.xlsx`. Путь и соответствие колонок заданы в [Configuration.p.cpp](../../Sources/PersonalEventsBuilder.Core/Configuration/Configuration.p.cpp). Кнопка обновления перечитывает книгу. При ошибке обновления предыдущая выборка остаётся доступной.

В полях `ПІБ` и `Рапорт.ПІБ` с лупой Enter или выход из редактора подтверждает значение и запускает поиск. Escape отменяет ввод. Во время набора запросов нет. Если загрузка ещё идёт, подтверждённое значение обрабатывается после неё. [PersonnelSource](../../Sources/PersonalEventsBuilder.Core/Data/PersonnelSource.p.h) ищет подстроку длиной от 2 до 255 символов без учёта регистра в загруженном снимке. Возвращаются первые 50 совпадений в порядке ФИО и ИПН. Очистка ввода убирает строки. Новый подтверждённый запрос отменяет предыдущий поиск.

На время поиска `OperationPresenter` блокирует таблицу. Кнопка с часами в заголовке окна открывает историю операций за сеанс.

## Проверка

[Тест формы](../../Tests/PersonalEventsBuilder/FormLayout.cpp) проверяет расположение полей во всех режимах, добавление документа и сохранение значений, геометрию таблицы и проверку числа строк.

После сборки Debug x64 из корня репозитория в x64 Native Tools Command Prompt выполните

```cmd
cl /EHsc /std:c++20 /utf-8 /MDd /I Includes\PersonalEventsBuilder.Core /I Includes\Excel.Core ^
  /I Includes\DataTransfer.Core /I Includes\Reflaction.Core ^
  /Fo!artifacts\FormLayoutTest.obj /Fe!artifacts\FormLayoutTest.exe Tests\PersonalEventsBuilder\FormLayout.cpp ^
  !artifacts\projects\x64\msbuild\UnitOffice.PersonalEventsBuilder.Core.Static\Debug\bin\UnitOffice.PersonalEventsBuilder.Core.Static.lib ^
  !artifacts\projects\x64\msbuild\UnitOffice.Excel.Core.Static\Debug\bin\UnitOffice.Excel.Core.Static.lib !artifacts\projects\x64\msbuild\UnitOffice.Xml.Core.Static\Debug\bin\UnitOffice.Xml.Core.Static.lib ole32.lib oleaut32.lib uuid.lib xmllite.lib
!artifacts\FormLayoutTest.exe
```

Для проверки с реальной книгой запустите `!artifacts\FormLayoutTest.exe --personnel`. Проверка предполагает наличие совпадений для `бонд`.