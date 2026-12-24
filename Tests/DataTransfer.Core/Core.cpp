#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include <stdexcept>
#include <cassert>
#include <utility>
#include <string>
#include <vector>

namespace dt = unitoffice::datatransfer::core;
namespace refl = unitoffice::reflaction::core;

template<>
struct dt::TransferTraits<int, dt::operations::Replace, std::wstring> {
    template<class TObject, class TPath>
    static void Execute(int source, const dt::operations::Replace&, refl::Accessor<TObject, TPath>& target) {
        if (source < 0) {
            throw std::runtime_error("Negative value");
        }
        if (!target.Set(std::to_wstring(source))) {
            throw std::runtime_error("Rejected text");
        }
    }
};

struct AddScaled {
    int factor;
};

template<>
struct dt::TransferTraits<int, AddScaled, int> {
    template<class TObject, class TPath>
        requires refl::concepts::ReferenceablePath<TPath, TObject>
    static void Execute(int source, const AddScaled& operation, refl::Accessor<TObject, TPath>& target) {
        target.Ref() += source * operation.factor;
    }
};

namespace tests {
    struct Input {
        int number;
        std::vector<int> items;
        std::vector<std::vector<int>> batches;
    };

    struct Output {
        std::wstring text;
        std::vector<int> history;
        std::vector<std::vector<std::wstring>> batches;
        int number{};

        int GetNumber() const {
            return this->number;
        }

        bool SetNumber(int value) {
            this->number = value;
            if (value == 9) {
                throw std::runtime_error("Setter failed after write");
            }
            return value != 8;
        }
    };

    struct InputDesc : dt::TransferEntityDescBase<InputDesc, Input> {};
    struct NumberPath {
        using Root_t = Output;
        using Value_t = int;

        int Get(const Output& output) const {
            return output.GetNumber();
        }

        bool Set(Output& output, int value) const {
            return output.SetNumber(value);
        }
    };
    struct OutputDesc : dt::TransferEntityDescBase<OutputDesc, Output> {};
    inline constexpr InputDesc cx_Input{};
    inline constexpr OutputDesc cx_Output{};
    inline constexpr auto number = refl::field(L"number", &Output::GetNumber, &Output::SetNumber);
    inline constexpr auto trans_Values = dt::TransferDesc{
        cx_Input / &Input::number >> dt::replace >> cx_Output / &Output::text,
        cx_Input / &Input::items >> dt::append >> cx_Output / &Output::history,
        cx_Input / &Input::number >> dt::append >> cx_Output / &Output::history,
        cx_Input / &Input::batches >> cx_Output / &Output::batches,
        cx_Input / &Input::number >> cx_Output / number
    };

    static_assert(dt::concepts::Transferable<int, std::wstring>);
    static_assert(!dt::concepts::Transferable<std::wstring, int>);
    static_assert(!dt::concepts::Transferable<int, const int>);
    static_assert(dt::concepts::Transferable<std::vector<int>, std::vector<int>>);
    static_assert(dt::concepts::Transferable<std::vector<int>, std::vector<std::wstring>>);

    static_assert(dt::concepts::Transferable<int, std::vector<int>, dt::operations::Append>);
    static_assert(!dt::concepts::Transferable<int, int, dt::operations::Append>);

    void Operations() {
        Input input{ 7, { 1, 2 }, { { 3 }, {}, { 4, 5 } } };
        Output output{ L"old", { 0 }, { { L"before" } }, 1 };
        dt::Transfer transfer{ trans_Values };
        transfer.Bind(cx_Input, input).Bind(cx_Output, output).Execute();
        assert(output.text == L"7" && output.number == 7);
        assert((output.history == std::vector<int>{ 0, 1, 2, 7 }));
        assert((output.batches == std::vector<std::vector<std::wstring>>{ { L"3" }, {}, { L"4", L"5" } }));

        constexpr auto trans_Custom = dt::TransferDesc{
            cx_Input / &Input::number >> AddScaled{ 2 } >> cx_Output / &Output::number,
            cx_Output / &Output::history >> dt::append >> cx_Output / &Output::history
        };
        Output copy = output;
        dt::Transfer{ trans_Custom }.Bind(cx_Input, input).Bind(cx_Output, copy).Execute();
        assert(copy.number == 21);
        assert((copy.history == std::vector<int>{ 0, 1, 2, 7, 0, 1, 2, 7 }));

        // Сеттер уже изменил значение, когда сообщил об ошибке.
        const auto saved = output;
        input.batches = { { 6 } };
        for (const int rejected : { 8, 9 }) {
            input.number = rejected;
            try {
                transfer.Execute();
                assert(false);
            } catch (const std::runtime_error&) {
                assert(output.number == saved.number && output.text == saved.text);
                assert(output.history == saved.history && output.batches == saved.batches);
            }
        }

        // Сбой преобразования внутри коллекции откатывает предыдущие добавления.
        input.number = 2;
        input.batches = { { 3, -1 } };
        try {
            transfer.Execute();
            assert(false);
        } catch (const std::runtime_error&) {
            assert(output.text == saved.text && output.history == saved.history);
            assert(output.batches == saved.batches && output.number == saved.number);
        }

        // Успешный сеттер также откатывается при ошибке следующего правила.
        constexpr auto trans_SetFirst = dt::TransferDesc{
            cx_Input / &Input::number >> cx_Output / NumberPath{},
            trans_Custom,
            trans_Values
        };
        try {
            dt::Transfer{ trans_SetFirst }.Bind(cx_Input, input).Bind(cx_Output, output).Execute();
            assert(false);
        } catch (const std::runtime_error&) {
            assert(output.number == saved.number && output.history == saved.history);
        }

        // Обычная запись вектора заменяет его целиком, включая пустой результат.
        constexpr auto trans_Replace = dt::TransferDesc{ cx_Input / &Input::items >> cx_Output / &Output::history };
        input.items.clear();
        dt::Transfer{ trans_Replace }.Bind(cx_Input, input).Bind(cx_Output, output).Execute();
        assert(output.history.empty());
    }

    struct Person {
        std::wstring name;
        int rank{};
    };

    struct Row;

    struct RowDesc : dt::TransferEntityDescBase<RowDesc, Row> {};

    struct Row {
        const RowDesc& rowDesc;
        Person person;
        int* reads{};

        const RowDesc& GetTransferDesc() const {
            return this->rowDesc;
        }

        int ReadRank() const {
            if (this->reads) {
                ++*this->reads;
            }
            if (this->person.rank < 0) {
                throw std::runtime_error("Rejected rank");
            }
            return this->person.rank;
        }
    };

    struct Report;

    struct ReportDesc : dt::TransferEntityDescBase<ReportDesc, Report> {};

    struct Report {
        const ReportDesc& reportDesc;
        Person author;

        const ReportDesc& GetTransferDesc() const {
            return this->reportDesc;
        }
    };
}

template<>
struct dt::TransactionTraits<tests::Row> {
    static tests::Person Save(const tests::Row& row) {
        return row.person;
    }

    static void Restore(tests::Row& row, tests::Person& snapshot) noexcept {
        std::swap(row.person, snapshot);
    }
};

template<>
struct dt::TransactionTraits<tests::Report> {
    static tests::Person Save(const tests::Report& report) {
        return report.author;
    }

    static void Restore(tests::Report& report, tests::Person& snapshot) noexcept {
        std::swap(report.author, snapshot);
    }
};

namespace tests {
    struct ByValue {
        struct Desc : dt::TransferEntityDescBase<Desc, ByValue> {};
        Desc GetTransferDesc() const;
    };

    struct WrongRole {
        const RowDesc& GetTransferDesc() const;
    };

    static_assert(dt::concepts::TransferEntity<Row>);
    static_assert(dt::concepts::TransferEntity<const Report>);
    static_assert(!dt::concepts::TransferEntity<Person>);
    static_assert(!dt::concepts::TransferEntity<ByValue>);
    static_assert(!dt::concepts::TransferEntity<WrongRole>);

    inline constexpr RowDesc cx_Personnel{};
    inline constexpr RowDesc cx_Candidates{};
    inline constexpr ReportDesc cx_Report{};
    inline constexpr auto name = refl::field(L"name", refl::Path{ &Row::person, &Person::name });
    inline constexpr auto rank = refl::Path{ &Row::person, &Person::rank };
    inline constexpr auto checkedRank = refl::field(L"rank", &Row::ReadRank);

    inline constexpr auto trans_Import = dt::TransferDesc{
        cx_Personnel / name >> cx_Candidates / &Row::person / &Person::name,
        cx_Personnel / rank >> cx_Candidates / rank
    };
    inline constexpr auto trans_Apply = dt::TransferDesc{
        cx_Candidates / name >> cx_Report / &Report::author / &Person::name,
        cx_Candidates / checkedRank >> cx_Report / &Report::author / &Person::rank
    };
    inline constexpr auto trans_All = trans_Import >> trans_Apply;

    void Automatic() {
        int reads = 0;
        const Row source{ cx_Personnel, { L"First", 7 } };
        Row candidate{ cx_Candidates, {}, &reads };
        Report report{ cx_Report, {} };
        dt::Transfer::st_Execute(trans_All, report, candidate, source);
        assert(reads == 1);
        assert(candidate.person.name == source.person.name);
        assert(report.author.name == source.person.name && report.author.rank == 7);

        // Совпадающее описание у двух экземпляров требует явного выбора.
        try {
            dt::Transfer::st_Execute(trans_All, report, candidate, source, source);
            assert(false);
        } catch (const std::invalid_argument&) {
            assert(reads == 1);
        }
    }

    void Explicit() {
        Row first{ cx_Personnel, { L"A", 1 } };
        Row second{ cx_Personnel, { L"B", 2 } };
        Row output{ cx_Personnel, {} };
        dt::Transfer transfer{ trans_Import };
        transfer.Bind(cx_Personnel, first).Bind(cx_Candidates, output).Execute();
        assert(output.person.name == L"A");
        transfer.Bind(cx_Personnel, second);
        transfer.Execute();
        assert(output.person.name == L"B" && output.person.rank == 2);

        // Обычные структуры без GetTransferDesc тоже можно привязать явно.
        struct PersonDesc : dt::TransferEntityDescBase<PersonDesc, Person> {};
        static constexpr PersonDesc cx_From{};
        static constexpr PersonDesc cx_To{};
        constexpr auto trans_Copy = dt::TransferDesc{ cx_From / &Person::name >> cx_To / &Person::name };
        dt::Transfer{ trans_Copy }.Bind(cx_To, second.person).Bind(cx_From, first.person).Execute();
        assert(second.person.name == L"A" && second.person.rank == 2);
    }

    void CopyFailure() {
        struct Value {
            int number{};

            explicit Value(int number)
                : number{ number } {
            }

            Value(const Value& value)
                : number{ value.number } {
                if (this->number < 0) {
                    throw std::runtime_error("Copy failed");
                }
            }

            Value(Value&&) noexcept = default;
            Value& operator=(Value&&) noexcept = default;
        };
        struct Record {
            Value first;
            Value second;
        };
        struct RecordDesc : dt::TransferEntityDescBase<RecordDesc, Record> {};
        static constexpr RecordDesc cx_From{};
        static constexpr RecordDesc cx_To{};
        constexpr auto trans_Copy = dt::TransferDesc{
            cx_From / &Record::first >> cx_To / &Record::first,
            cx_From / &Record::second >> cx_To / &Record::second
        };
        const Record source{ Value{ 1 }, Value{ -1 } };
        Record target{ Value{ 3 }, Value{ 4 } };
        try {
            dt::Transfer{ trans_Copy }.Bind(cx_From, source).Bind(cx_To, target).Execute();
            assert(false);
        } catch (const std::runtime_error&) {
            assert(target.first.number == 3 && target.second.number == 4);
        }
    }

    void Rollback() {
        int reads = 0;
        Row source{ cx_Personnel, { L"Rejected", -1 } };
        Row candidate{ cx_Candidates, { L"Original", 5 }, &reads };
        Report report{ cx_Report, { L"Author", 2 } };
        constexpr auto trans_Repeated = dt::TransferDesc{
            trans_Import,
            cx_Personnel / name >> cx_Report / &Report::author / &Person::name,
            trans_Apply
        };
        try {
            dt::Transfer::st_Execute(trans_Repeated, source, candidate, report);
            assert(false);
        } catch (const std::runtime_error&) {
            assert(reads == 1);
            assert(candidate.person.name == L"Original" && candidate.person.rank == 5);
            assert(report.author.name == L"Author" && report.author.rank == 2);
        }

        // Ошибку в последнем правиле обнаруживаем до первого вызова геттера.
        constexpr auto trans_Check = dt::TransferDesc{
            cx_Candidates / checkedRank >> cx_Report / &Report::author / &Person::rank,
            trans_Import
        };
        try {
            dt::Transfer::st_Execute(trans_Check, candidate, report);
            assert(false);
        } catch (const std::invalid_argument&) {
            assert(reads == 1);
        }
        try {
            dt::Transfer::st_Execute(trans_Check, std::as_const(candidate), report, source);
            assert(false);
        } catch (const std::invalid_argument&) {
            assert(reads == 1);
        }
    }
}

namespace table {
    struct ExcelRow {
        std::vector<std::wstring> cells;
    };

    using ExcelTable_t = std::vector<ExcelRow>;

    struct Row {
        std::size_t index;
        constexpr bool operator==(const Row&) const = default;
    };

    struct Column {
        std::size_t index;
    };

    struct Cell {
        std::size_t row;
        std::size_t column;
    };
}

template<>
struct refl::PathTraits<table::ExcelTable_t, table::Row> {
    using Value_t = table::ExcelRow;

    static const Value_t& Get(const table::ExcelTable_t& excelTable, table::Row row) {
        return excelTable.at(row.index);
    }

    static Value_t& Ref(table::ExcelTable_t& excelTable, table::Row row) {
        return excelTable.at(row.index);
    }
};

template<>
struct refl::PathTraits<table::ExcelRow, table::Column> {
    using Value_t = std::wstring;

    static Value_t Get(const table::ExcelRow& excelRow, table::Column column) {
        return excelRow.cells.at(column.index);
    }

    static bool Set(table::ExcelRow& excelRow, table::Column column, const Value_t& value) {
        if (value.empty()) {
            return false;
        }
        excelRow.cells.at(column.index) = value;
        return true;
    }
};

template<>
struct refl::PathTraits<table::ExcelTable_t, table::Cell> {
    using Value_t = std::wstring;

    static const Value_t& Get(const table::ExcelTable_t& excelTable, table::Cell cell) {
        return excelTable.at(cell.row).cells.at(cell.column);
    }
};

namespace table {
    namespace concepts {
        template<class TPath, class TSegment>
        concept CanAppend = requires(TPath path, TSegment segment) { path / segment; };
    }

    void CheckTransfers() {
        struct Person {
            std::wstring name;
        };
        struct Form {
            std::wstring authorName;
            std::wstring recipientName;
        };
        static constexpr dt::TransferEntityDesc<ExcelTable_t> tbPersonnel{};
        static constexpr dt::TransferEntityDesc<Person> objAuthor{};
        static constexpr dt::TransferEntityDesc<Person> objRecipient{};
        static constexpr dt::TransferEntityDesc<Form> form{};
        static constexpr auto row = tbPersonnel / Row{ 0 };
        static constexpr auto name = row / Column{ 1 };
        static constexpr auto cell = tbPersonnel / Cell{ 0, 0 };
        static_assert(!concepts::CanAppend<decltype(tbPersonnel), Column>);
        static_assert(!concepts::CanAppend<decltype(row), Row>);
        static_assert(!refl::concepts::WritablePath<decltype(cell.path)>);
        static_assert(refl::concepts::WritablePath<decltype(name.path)>);
        static_assert(!refl::concepts::ReferenceablePath<decltype(name.path)>);

        // Читаем значение по составному пути и записываем его в объект.
        ExcelTable_t data{ ExcelRow{ { L"First", L"Second" } } };
        Person author{};
        constexpr auto fill = dt::TransferDesc{ name >> objAuthor / &Person::name };
        dt::Transfer{ fill }.Bind(tbPersonnel, data).Bind(objAuthor, author).Execute();
        assert(author.name == L"Second");
        assert(name.path.RelativeTo(row.path).Get(data.front()) == author.name);
        assert((row / &ExcelRow::cells).Read(data).size() == 2);

        // Две декларации одного типа связываются с разными экземплярами.
        constexpr auto fillForm = dt::TransferDesc{
            objAuthor / &Person::name >> form / &Form::authorName,
            objRecipient / &Person::name >> form / &Form::recipientName,
        };
        const Person recipient{ L"Recipient" };
        Form mainForm{};
        dt::Transfer{ fillForm }.Bind(objRecipient, recipient).Bind(form, mainForm).Bind(objAuthor, author).Execute();
        assert(mainForm.authorName == author.name && mainForm.recipientName == recipient.name);

        // Ошибка второго правила откатывает запись в ячейку.
        author.name.clear();
        constexpr auto save = dt::TransferDesc{
            cell >> name,
            objAuthor / &Person::name >> name,
        };
        dt::Transfer transfer{ save };
        transfer.Bind(tbPersonnel, data).Bind(objAuthor, author);
        try {
            transfer.Execute();
            assert(false);
        } catch (const std::runtime_error&) {
            assert(name.Read(data) == L"Second");
        }
        author.name = L"Third";
        transfer.Execute();
        assert(name.Read(data) == author.name);
    }
}

int main() {
    table::CheckTransfers();
    {
        struct NumberDesc : dt::TransferEntityDescBase<NumberDesc, int> {};
        static_assert(!dt::concepts::TransferOperand<NumberDesc>);
        static constexpr NumberDesc source{};
        static constexpr NumberDesc target{};
        static constexpr auto copy = dt::TransferDesc{ source >> target };
        const int input = 42;
        int output = 0;
        dt::Transfer{ copy }.Bind(source, input).Bind(target, output).Execute();
        assert(output == input);

        struct Number {
            const NumberDesc& desc;
            int value;

            const NumberDesc& GetTransferDesc() const { return this->desc; }
            int& GetData() { return this->value; }
            const int& GetData() const { return this->value; }
        };
        const Number first{ source, 17 };
        Number second{ target, 0 };
        dt::Transfer::st_Execute(copy, second, first);
        assert(second.value == first.value && &second.GetTransferDesc() == &target);
        try {
            dt::Transfer::st_Execute(copy, first, std::as_const(second));
            assert(false);
        } catch (const std::invalid_argument&) {
            assert(second.value == 17);
        }
    }
    tests::Operations();
    tests::Automatic();
    tests::Explicit();
    tests::CopyFailure();
    tests::Rollback();
}