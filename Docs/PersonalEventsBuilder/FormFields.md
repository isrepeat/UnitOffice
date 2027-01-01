# Форма PersonalEventsBuilder

[EventModeCatalog](../../Sources/PersonalEventsBuilder.Core/Modes/EventModeCatalog.cpp) задаёт группы полей для каждого режима. [FormComposition](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Composition/FormComposition.p.h) определяет основную строку, кнопки и расположение дополнительных групп.

В [описании полей](../../Sources/PersonalEventsBuilder.Core/Definitions/Nodes/Form.p.h) `regionId` определяет регион раскладки и навигации. В `.value` указывается типизированный путь DataTransfer, например `TOutputs::outPerson.entity / &data::Personal::fullName / &data::DeclinableText::nominative`. [EventDraft](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Data/EventDraft.h) владеет данными события. Поля с одинаковым путём видят одно значение. Для повторяющихся документов экземпляр определяется индексом группы, а путь разрешается при каждом обращении.

[EventBuilder](../../Sources/PersonalEventsBuilder.Core/EventBuilder.cpp) переносит общие значения и основной документ в следующий режим. При выборе режима обе раскладки создаются заново. Отсутствующие поля сохраняют значения в черновике, очищенные поля сохраняют пустую строку. Дополнительные документы удаляются, предусмотренные режимом расширенные строки появляются пустыми. Номер документа в основной строке сохраняется. При смене режима таблица кандидатов создаётся заново. Смена режима сама по себе не запускает поиск. `Workspace::UpdateCandidates` заполняет её и пересчитывает раскладку. `Workspace::AddDocument()` создаёт отдельную группу полей для каждого дополнительного документа.

## Поиск кандидатов

При первом открытии страницы приложение асинхронно загружает лист `ОС$` книги `ШПО.xlsx`. Путь и соответствие колонок заданы в [Configuration.p.cpp](../../Sources/PersonalEventsBuilder.Core/Configuration/Configuration.p.cpp). Кнопка обновления перечитывает книгу. При ошибке обновления предыдущая выборка остаётся доступной.

В полях `ПІБ`, `ІПН` и `Рапорт.ПІБ` с лупой Enter или выход из редактора подтверждает значение и запускает поиск. Escape отменяет ввод. Во время набора запросов нет. Если загрузка ещё идёт, подтверждённое значение обрабатывается после неё. [PersonnelSource](../../Sources/PersonalEventsBuilder.Core/Data/PersonnelSource.p.h) ищет подстроку длиной от 2 до 255 символов без учёта регистра в загруженном снимке. Возвращаются первые 50 совпадений в порядке ФИО и ИПН. Очистка ввода убирает строки. Новый подтверждённый запрос отменяет предыдущий поиск.

На время поиска `OperationPresenter` блокирует таблицу. Кнопка с часами в заголовке окна открывает историю операций за сеанс.

## Применение кандидата

Enter в ячейке таблицы или двойной щелчок по ней применяет строку. Во время поиска команда заблокирована. Для военнослужащего заполняются ФИО, звание, РНОКПП, код и название должности. Для рапортующего заполняются ФИО, звание и код должности. Значения другой группы сохраняются.

[Composition::SearchFields](../../Sources/PersonalEventsBuilder.Core/Definitions/Composition.p.h) связывает ФИО и ИПН военнослужащего и ФИО рапортующего с колонками ШПО. Для каждой группы полей `CandidateRoute` указывает связь применения и набор видимых колонок. [CandidatePipeline](../../Sources/PersonalEventsBuilder.Core/Search/CandidatePipeline.p.h) при компиляции проверяет уникальность полей и совпадение дескриптора кандидата при чтении и применении.

[Pipeline](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Udk/Pipeline/Pipeline.h) проверяет при компиляции совпадение контрактов соседних узлов и направление портов. В `Composition::readCandidate` оператор `ReadPersonal` получает представление строки Excel и возвращает готовый `Personal`. Только после успешного чтения всех колонок объект попадает в `nodeCandidates.inCandidate`.

При выборе строки поле поиска определяет один из двух маршрутов. `applyCandidate` записывает выбранного кандидата в `nodeDraft.inPerson`, а `applyReportAuthor` в `nodeDraft.inReportAuthor`. Оба порта принимают весь черновик как корневой объект. Метод `.Between(...)` связывает порты с объектами при вызове `Execute`. Примеры ветвления, вложенных конвейеров и ожидания событий приведены в [руководстве Udk Pipeline](Pipeline.md).

[CandidateRows](../../Sources/PersonalEventsBuilder.Core/Search/CandidateRows.p.h) один раз выполняет [DataTransfer](../DataTransfer.Core.md) для каждой строки. Таблица показывает только объявленные колонки. `Workspace::ApplyCandidate` применяет ту же строку целиком. ИПН и название должности рапортующего сохраняются без визуальных полей. Ручное изменение ФИО рапортующего сбрасывает оба скрытых значения.

После записи всей строки уведомления получают изменённые поля, затем одно событие `PreviewChanged` обновляет превью. Повторное применение идентичных значений не вызывает уведомлений.

## Асинхронные операции

В Core `EventBuilder` задаёт тип операции, фоновую работу и применение результата. [OperationManager](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Udk/Operations/OperationManager.h) ведёт активные операции. [OperationRunner](../../Sources/Windows/PersonalEventsBuilder.WinRt/Udk/Operations/OperationRunner.p.h) выполняет работу в фоне, возвращается в поток владельца и пропускает применение отменённого результата.

WinRT передаёт числовой `OperationTypeId`. [Адаптер PEB](../../Sources/Windows/PersonalEventsBuilder/States/Operations.cs) сопоставляет его с локализованным названием и передаёт каждый снимок в [OperationRegistry](../../Sources/Windows/PersonalEventsBuilder/UDK/WinUI/Operations/OperationRegistry.cs). Уведомления о завершении приходят по одному. Реестр определяет завершённую операцию по исчезнувшему идентификатору, поэтому объединять несколько событий `Changed` в одно нельзя.

Для нового типа операции добавьте идентификатор в `OperationTypeMembers.h` и название в адаптере PEB и ресурсах. Для блокировки конкретной области получите состояние через `operations.GetState(WinRt.enums.OperationType.SearchCandidates)` и привяжите его к `OperationPresenter.OperationState`. Приложение определяет внешний вид блокировки и истории в `Controls/OperationPresenter.xaml` и `Controls/OperationsIndicator.xaml`. Индикатор в заголовке окна получает весь реестр и показывает последние 20 завершённых операций.

## Предпросмотр

Для «З лікування» отдельная группа содержит полное и сокращённое названия больницы. Пустые колонки таблицы выровнены по этим полям. [Предпросмотр](Templates.md) читает подтверждённые значения и добавленные документы. При обновлении источников вместе с ШПО загружаются справочники падежей.

## Проверка

[Тест формы](../../Tests/PersonalEventsBuilder/FormLayout.cpp) проверяет расположение полей во всех режимах, добавление документа и сохранение значений, геометрию таблицы и проверку числа строк.

После сборки Debug x64 из корня репозитория в x64 Native Tools Command Prompt выполните

```cmd
cl /EHsc /std:c++20 /utf-8 /MDd /I Includes\PersonalEventsBuilder.Core /I Includes\Excel.Core /I Projects\!Generated\Includes ^
  /I Includes\Localization.Core /I Includes\DataTransfer.Core /I Includes\Reflaction.Core /I "%USERPROFILE%\.nuget\packages\universaldevkit.helpers\0.1.2\include" ^
  /Fo!artifacts\FormLayoutTest.obj /Fe!artifacts\FormLayoutTest.exe Tests\PersonalEventsBuilder\FormLayout.cpp ^
  !artifacts\projects\x64\msbuild\UnitOffice.PersonalEventsBuilder.Core.Static\Debug\bin\UnitOffice.PersonalEventsBuilder.Core.Static.lib ^
  !artifacts\projects\x64\msbuild\UnitOffice.Templates.Core.Static\Debug\bin\UnitOffice.Templates.Core.Static.lib !artifacts\projects\x64\msbuild\UnitOffice.Localization.Core.Static\Debug\bin\UnitOffice.Localization.Core.Static.lib !artifacts\projects\x64\msbuild\UnitOffice.Excel.Core.Static\Debug\bin\UnitOffice.Excel.Core.Static.lib !artifacts\projects\x64\msbuild\UnitOffice.Xml.Core.Static\Debug\bin\UnitOffice.Xml.Core.Static.lib ole32.lib oleaut32.lib uuid.lib xmllite.lib
!artifacts\FormLayoutTest.exe
```

Для проверки с реальными книгами ШПО и «Установи.xlsx» запустите `!artifacts\FormLayoutTest.exe --personnel`. Проверка предполагает наличие совпадений для `бонд` и заполненные справочники падежей.