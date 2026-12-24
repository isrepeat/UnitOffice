# Форма PersonalEventsBuilder

[EventModeCatalog](../../Sources/PersonalEventsBuilder.Core/EventModeCatalog.cpp) задаёт группы полей для каждого режима. [FormComposition](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Composition/FormComposition.p.h) определяет основную строку, кнопки и расположение дополнительных групп.

В [описании полей](../../Sources/PersonalEventsBuilder.Core/Definitions/Personnel.p.h) указываются регион, ключ подписи и при необходимости режим чтения. Каждый экземпляр поля хранит собственный текст. WinRT читает и изменяет его через `GetValue()` и `SetValue()`.

[EventBuilder](../../Sources/PersonalEventsBuilder.Core/EventBuilder.cpp) хранит раскладку каждого посещённого режима. При возвращении к режиму введённый текст сохраняется. Каждый дополнительный документ получает отдельную группу полей.

## Проверка

[Тест формы](../../Tests/PersonalEventsBuilder/FormLayout.cpp) проверяет расположение полей во всех режимах, добавление документа и сохранение значений, геометрию таблицы и проверку числа строк.

После сборки Debug x64 из корня репозитория в x64 Native Tools Command Prompt выполните

```cmd
cl /EHsc /std:c++20 /utf-8 /MDd /I Includes\PersonalEventsBuilder.Core /I Includes\Excel.Core ^
  /Fo!artifacts\FormLayoutTest.obj /Fe!artifacts\FormLayoutTest.exe Tests\PersonalEventsBuilder\FormLayout.cpp ^
  !artifacts\projects\x64\msbuild\UnitOffice.PersonalEventsBuilder.Core.Static\Debug\bin\UnitOffice.PersonalEventsBuilder.Core.Static.lib
!artifacts\FormLayoutTest.exe
```