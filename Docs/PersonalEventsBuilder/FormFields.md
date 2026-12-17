# Форма PersonalEventsBuilder в LastRefact

[EventModeCatalog](../../Sources/PersonalEventsBuilder.Core/EventModeCatalog.cpp) перечисляет режимы и дополнительные группы полей каждого режима. [FormComposition](../../Sources/PersonalEventsBuilder.Core/Presentation/Form/Composition/FormComposition.p.h) задаёт общую строку, кнопки и положение дополнительных групп. `FieldDesc` задаёт идентификатор региона, ключ подписи и признак доступности только для чтения. `FormCompositor` вычисляет границы и сохраняет их вместе с описанием в `grid::GridRegion<FieldDesc>`.

[EventBuilder](../../Sources/PersonalEventsBuilder.Core/EventBuilder.cpp) хранит раскладку каждого посещённого режима до закрытия страницы. При переключении между режимами введённый текст сохраняется. Дополнительный документ получает отдельную группу полей.

Для каждого экземпляра поля `FormBuilder` создаёт [Field](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/Field.h). Он хранит ключ подписи и значение, проверяет доступность записи и сообщает, изменился ли текст. `Field` наследует `FieldDesc` приватно и открывает описание для чтения через `GetDesc()`. Размещение группы доступно через `GetPlacement()`. Сетка и WinRT хранят `std::shared_ptr<Field>` и используют один экземпляр поля. При записи через `IFormField.Value` обёртка отправляет `PropertyChanged` только при изменении текста. Загрузка книг, поиск кандидатов, привязки предметной модели и предпросмотр в этой ветке удалены.

## Проверка

После сборки Debug x64 из корня репозитория в x64 Native Tools Command Prompt выполните

```cmd
cl /EHsc /std:c++20 /utf-8 /MDd /I Includes\PersonalEventsBuilder.Core ^
  /Fo!artifacts\FormLayoutTest.obj /Fe!artifacts\FormLayoutTest.exe Tests\PersonalEventsBuilder\FormLayout.cpp ^
  !artifacts\projects\x64\msbuild\UnitOffice.PersonalEventsBuilder.Core.Static\Debug\bin\UnitOffice.PersonalEventsBuilder.Core.Static.lib
!artifacts\FormLayoutTest.exe
```