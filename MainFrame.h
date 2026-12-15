
#pragma once

#include <wx/wx.h>
#include <wx/notebook.h>
#include <wx/listctrl.h>
#include <wx/dcbuffer.h>

#include <fstream>
#include <sstream>
#include <random>
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

#include "SparseVector.h"
#include "FileManager.h"
#include "SortedSequence.h"
#include "Benchmark.h"
#include "UnqPtr.h"

namespace my_labs {

// ===== Данные для графика =====

struct BenchmarkPoint {
    int size;
    int order;

    double treeBuild;
    double arrayBuild;
    double treeSearch;
    double arraySearch;
};


// ===== Панель графика =====

class GraphPanel : public wxPanel {
private:
    DynamicArray<BenchmarkPoint> points;

    int order = 0;
    bool search = false;

    void OnPaint(wxPaintEvent&) {
        wxAutoBufferedPaintDC dc(this);

        dc.SetBackground(wxBrush(*wxWHITE));
        dc.Clear();
        dc.SetTextForeground(*wxBLACK);

        int width = GetClientSize().GetWidth();
        int height = GetClientSize().GetHeight();

        if (width < 150 || height < 150) {
            return;
        }

        int left = 75;
        int right = width - 35;
        int top = 40;
        int bottom = height - 45;

        double maxTime = 0;
        int maxSize = 0;

        for (int i = 0; i < points.GetSize(); i++) {
            BenchmarkPoint p = points.Get(i);

            if (p.order != order) continue;

            double a = search ? p.treeSearch : p.treeBuild;
            double b = search ? p.arraySearch : p.arrayBuild;

            maxTime = std::max(maxTime, std::max(a, b));
            maxSize = std::max(maxSize, p.size);
        }

        if (maxSize == 0) {
            dc.DrawText(
                "Run benchmark to display graph", 20, 20
            );
            return;
        }

        if (maxTime == 0) maxTime = 1;

        maxTime *= 1.1;

        // Сетка

        for (int i = 0; i <= 4; i++) {
            int y = bottom - (bottom - top) * i / 4;

            dc.SetPen(wxPen(wxColour(220, 220, 220)));
            dc.DrawLine(left, y, right, y);

            dc.DrawText(
                wxString::Format("%.3f", maxTime * i / 4),
                5, y - 8
            );
        }

        // Оси

        dc.SetPen(wxPen(*wxBLACK));

        dc.DrawLine(left, top, left, bottom);
        dc.DrawLine(left, bottom, right, bottom);

        dc.DrawText("Time (ms)", 5, 8);
        dc.DrawText("Elements", right - 65, bottom + 22);

        for (int i = 0; i <= 4; i++) {
            int x = left + (right - left) * i / 4;

            dc.DrawText(
                wxString::Format(
                    "%.0f", maxSize * (i / 4.0)
                ),
                x - 12, bottom + 5
            );
        }

        // Линии AVL и массива

        for (int type = 0; type < 2; type++) {
            wxColour color = type == 0
                ? wxColour(40, 110, 220)
                : wxColour(220, 70, 50);

            dc.SetPen(wxPen(color, 2));
            dc.SetBrush(wxBrush(color));

            bool first = true;

            int prevX = 0;
            int prevY = 0;

            for (int i = 0; i < points.GetSize(); i++) {
                BenchmarkPoint p = points.Get(i);

                if (p.order != order) continue;

                double time;

                if (type == 0) {
                    time = search
                        ? p.treeSearch
                        : p.treeBuild;
                } else {
                    time = search
                        ? p.arraySearch
                        : p.arrayBuild;
                }

                int x = left + static_cast<int>(
                    (right - left) *
                    static_cast<double>(p.size) / maxSize
                );

                int y = bottom - static_cast<int>(
                    (bottom - top) * time / maxTime
                );

                if (!first) {
                    dc.DrawLine(prevX, prevY, x, y);
                }

                dc.DrawCircle(x, y, 4);

                prevX = x;
                prevY = y;

                first = false;
            }
        }

        // Легенда

        dc.SetTextForeground(wxColour(40, 110, 220));
        dc.DrawText("AVL Tree", left, 10);

        dc.SetTextForeground(wxColour(220, 70, 50));
        dc.DrawText("Sorted Array", left + 110, 10);
    }

public:
    GraphPanel(wxWindow* parent)
        : wxPanel(parent), points(0)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(wxSize(-1, 240));

        Bind(wxEVT_PAINT, &GraphPanel::OnPaint, this);
    }

    void setData(const DynamicArray<BenchmarkPoint>& data) {
        points = data;
        Refresh();
    }

    void setMode(int newOrder, bool newSearch) {
        order = newOrder;
        search = newSearch;

        Refresh();
    }
};


// ===== Главное окно =====

class MainFrame : public wxFrame {
private:

    UnqPtr<SparseVector<int>> current;

    wxTextCtrl* sizeInput;
    wxTextCtrl* indexInput;
    wxTextCtrl* valueInput;
    wxTextCtrl* countInput;

    wxListCtrl* vectorList;

    wxStaticText* vectorInfo;
    wxStaticText* fileInfo;
    wxStaticText* benchmarkInfo;

    wxTextCtrl* benchmarkSizes;
    wxListCtrl* benchmarkList;

    wxChoice* orderChoice;
    wxChoice* operationChoice;

    GraphPanel* graph;

    std::string csvData;


    // ===== Вспомогательные методы =====

    int readInt(wxTextCtrl* field) {
        long value;

        if (!field->GetValue().ToLong(&value) ||
            value < std::numeric_limits<int>::min() ||
            value > std::numeric_limits<int>::max()) {
            throw std::invalid_argument("Invalid integer");
        }

        return static_cast<int>(value);
    }

    template <typename Func>
    void safe(Func action) {
        try {
            action();
        } catch (const std::exception& e) {
            wxMessageBox(
                wxString::FromUTF8(e.what()),
                "Error",
                wxOK | wxICON_ERROR,
                this
            );
        }
    }

    template <typename Func>
    void addButton(
        wxPanel* panel,
        wxBoxSizer* sizer,
        const wxString& name,
        Func action)
    {
        wxButton* button = new wxButton(
            panel, wxID_ANY, name
        );

        sizer->Add(button, 0, wxALL, 5);

        button->Bind(
            wxEVT_BUTTON,
            [this, action](wxCommandEvent&) {
                safe(action);
            }
        );
    }

    wxTextCtrl* addField(
        wxPanel* panel,
        wxBoxSizer* sizer,
        const wxString& name,
        const wxString& value)
    {
        sizer->Add(
            new wxStaticText(panel, wxID_ANY, name),
            0, wxALL | wxALIGN_CENTER_VERTICAL, 5
        );

        wxTextCtrl* field = new wxTextCtrl(
            panel, wxID_ANY, value
        );

        sizer->Add(field, 1, wxALL, 5);

        return field;
    }


    // ===== Работа с разреженным вектором =====

    void refreshVector() {
        vectorList->DeleteAllItems();

        int row = 0;

        current->for_each([&](const Entry<int>& entry) {
            if (row >= 2000) return;

            vectorList->InsertItem(
                row,
                wxString::Format("%d", entry.index)
            );

            vectorList->SetItem(
                row, 1,
                wxString::Format("%d", entry.value)
            );

            row++;
        });

        wxString info = wxString::Format(
            "Vector size: %d | Non-zero elements: %d",
            current->getSize(),
            current->getNonZeroCount()
        );

        if (current->getNonZeroCount() > 2000) {
            info += " | Showing first 2000";
        }

        vectorInfo->SetLabel(info);

        sizeInput->SetValue(
            wxString::Format("%d", current->getSize())
        );
    }

    void createVector() {
        int size = readInt(sizeInput);

        current = UnqPtr<SparseVector<int>>(
            new SparseVector<int>(size)
        );

        refreshVector();
    }

    void setValue() {
        int index = readInt(indexInput);
        int value = readInt(valueInput);

        current->set(index, value);

        refreshVector();
    }

    void getValue() {
        int index = readInt(indexInput);

        int value = current->get(index);

        valueInput->SetValue(
            wxString::Format("%d", value)
        );

        wxMessageBox(
            wxString::Format("Value: %d", value),
            "Search result",
            wxOK,
            this
        );
    }

    void removeValue() {
        int index = readInt(indexInput);

        current->set(index, 0);

        refreshVector();
    }

    void generateVector() {
        int size = readInt(sizeInput);
        int count = readInt(countInput);

        if (size < 0 || count < 0 || count > size) {
            throw std::invalid_argument(
                "Invalid size or non-zero count"
            );
        }

        UnqPtr<SparseVector<int>> generated(
            new SparseVector<int>(size)
        );

        std::mt19937 generator(std::random_device{}());

        std::uniform_int_distribution<int> values(
            1, 1000
        );

        for (int i = size - count; i < size; i++) {
            std::uniform_int_distribution<int> indices(0, i);

            int index = indices(generator);

            if (generated->get(index) != 0) {
                index = i;
            }

            generated->set(index, values(generator));
        }

        current = std::move(generated);

        refreshVector();
    }


    // ===== Работа с файлами =====

    bool loadFile(bool sparse) {
        wxFileDialog dialog(
            this,
            "Open vector",
            "",
            "",
            "Text files (*.txt)|*.txt|All files (*.*)|*.*",
            wxFD_OPEN | wxFD_FILE_MUST_EXIST
        );

        if (dialog.ShowModal() != wxID_OK) {
            return false;
        }

        std::string path(
            dialog.GetPath().ToUTF8().data()
        );

        if (sparse) {
            current = UnqPtr<SparseVector<int>>(
                new SparseVector<int>(
                    FileManager<int>::loadSparse(path)
                )
            );
        } else {
            current = UnqPtr<SparseVector<int>>(
                new SparseVector<int>(
                    FileManager<int>::load(path)
                )
            );
        }

        refreshVector();

        fileInfo->SetLabel(
            wxString("Loaded: ") + dialog.GetPath()
        );

        return true;
    }

    void saveFile() {
        wxFileDialog dialog(
            this,
            "Save vector",
            "",
            "vector.txt",
            "Text files (*.txt)|*.txt",
            wxFD_SAVE | wxFD_OVERWRITE_PROMPT
        );

        if (dialog.ShowModal() != wxID_OK) return;

        std::string path(
            dialog.GetPath().ToUTF8().data()
        );

        FileManager<int>::save(
            *current,
            path
        );

        fileInfo->SetLabel(
            wxString("Saved: ") + dialog.GetPath()
        );
    }


    // ===== Бенчмарки =====

    void updateGraph() {
        graph->setMode(
            orderChoice->GetSelection(),
            operationChoice->GetSelection() == 1
        );
    }

    // Бенчмарк на автоматически созданных данных

    void startBenchmark() {
        std::istringstream input(
            benchmarkSizes->GetValue().ToStdString()
        );

        DynamicArray<int> sizes(0);

        int size;
        int previous = 0;

        while (input >> size) {
            if (size <= previous || size > 50000) {
                throw std::invalid_argument(
                    "Use increasing sizes from 1 to 50000"
                );
            }

            sizes.Append(size);

            previous = size;
        }

        if (!input.eof() || sizes.GetSize() == 0) {
            throw std::invalid_argument("Invalid sizes");
        }

        wxBusyCursor busy;

        std::ostringstream out;

        out << "Size,Order,TreeBuild,ArrayBuild,"
            << "TreeSearch,ArraySearch\n";

        for (int i = 0; i < sizes.GetSize(); i++) {
            runBenchmark(sizes.Get(i), out);
        }

        csvData = out.str();

        benchmarkInfo->SetLabel(
            "Source: automatically generated data"
        );

        showBenchmarkResults();
    }


    // НОВОЕ: бенчмарк на данных из файла

    void startFileBenchmark(bool sparse) {
        if (!loadFile(sparse)) {
            return;
        }

        DynamicArray<Entry<int>> input(0);

        // Получаем ненулевые элементы загруженного вектора

        current->for_each([&](const Entry<int>& entry) {
            input.Append(entry);
        });

        int size = input.GetSize();

        if (size == 0) {
            throw std::invalid_argument(
                "No non-zero elements in file"
            );
        }

        wxBusyCursor busy;

        std::ostringstream out;

        out << "Size,Order,TreeBuild,ArrayBuild,"
            << "TreeSearch,ArraySearch\n";

        // 1. Возрастающий порядок

        compare(input, "Ascending", out);

        // 2. Убывающий порядок

        for (int i = 0; i < size / 2; i++) {
            swapElements(input, i, size - i - 1);
        }

        compare(input, "Descending", out);

        // 3. Случайный порядок

        std::mt19937 generator(42);

        for (int i = size - 1; i > 0; i--) {
            std::uniform_int_distribution<int> distribution(
                0, i
            );

            swapElements(
                input, i, distribution(generator)
            );
        }

        compare(input, "Random", out);

        csvData = out.str();

        wxString source = sparse
            ? "Sparse file"
            : "Dense file";

        benchmarkInfo->SetLabel(
            wxString("Source: ") + source +
            wxString::Format(
                " | Vector size: %d | Elements tested: %d",
                current->getSize(),
                size
            )
        );

        showBenchmarkResults();
    }


    // ===== Отображение результатов =====

    void showBenchmarkResults() {
        benchmarkList->DeleteAllItems();

        DynamicArray<BenchmarkPoint> points(0);

        std::istringstream input(csvData);
        std::string line;

        // Пропускаем заголовок CSV

        std::getline(input, line);

        int row = 0;

        while (std::getline(input, line)) {
            std::replace(
                line.begin(), line.end(), ',', ' '
            );

            std::istringstream stream(line);

            BenchmarkPoint point;
            std::string order;

            if (!(stream >> point.size
                         >> order
                         >> point.treeBuild
                         >> point.arrayBuild
                         >> point.treeSearch
                         >> point.arraySearch)) {
                throw std::runtime_error(
                    "Invalid benchmark result"
                );
            }

            if (order == "Ascending") {
                point.order = 0;
            } else if (order == "Descending") {
                point.order = 1;
            } else {
                point.order = 2;
            }

            points.Append(point);

            benchmarkList->InsertItem(
                row,
                wxString::Format("%d", point.size)
            );

            benchmarkList->SetItem(
                row, 1,
                wxString::FromUTF8(order.c_str())
            );

            benchmarkList->SetItem(
                row, 2,
                wxString::Format("%.6f", point.treeBuild)
            );

            benchmarkList->SetItem(
                row, 3,
                wxString::Format("%.6f", point.arrayBuild)
            );

            benchmarkList->SetItem(
                row, 4,
                wxString::Format("%.6f", point.treeSearch)
            );

            benchmarkList->SetItem(
                row, 5,
                wxString::Format("%.6f", point.arraySearch)
            );

            row++;
        }

        graph->setData(points);

        updateGraph();
    }


    // ===== Экспорт CSV =====

    void exportCSV() {
        if (csvData.empty()) {
            throw std::runtime_error(
                "Run benchmark first"
            );
        }

        wxFileDialog dialog(
            this,
            "Export results",
            "",
            "results.csv",
            "CSV files (*.csv)|*.csv",
            wxFD_SAVE | wxFD_OVERWRITE_PROMPT
        );

        if (dialog.ShowModal() != wxID_OK) return;

        std::string path(
            dialog.GetPath().ToUTF8().data()
        );

        std::ofstream file(path);

        if (!file.is_open()) {
            throw std::runtime_error("Cannot open file");
        }

        file << csvData;

        file.close();

        if (!file) {
            throw std::runtime_error("Write error");
        }

        wxMessageBox("Results saved", "Export");
    }


    // ===== Вкладка Sparse Vector =====

    void buildVectorPanel(wxPanel* panel) {
        wxBoxSizer* layout =
            new wxBoxSizer(wxVERTICAL);

        wxBoxSizer* createRow =
            new wxBoxSizer(wxHORIZONTAL);

        sizeInput = addField(
            panel, createRow, "Vector size:", "1000"
        );

        addButton(panel, createRow, "Create", [this]() {
            createVector();
        });

        layout->Add(
            createRow, 0, wxEXPAND | wxALL, 5
        );

        wxBoxSizer* editRow =
            new wxBoxSizer(wxHORIZONTAL);

        indexInput = addField(
            panel, editRow, "Index:", "0"
        );

        valueInput = addField(
            panel, editRow, "Value:", "0"
        );

        addButton(panel, editRow, "Set", [this]() {
            setValue();
        });

        addButton(panel, editRow, "Get", [this]() {
            getValue();
        });

        addButton(panel, editRow, "Remove", [this]() {
            removeValue();
        });

        layout->Add(
            editRow, 0, wxEXPAND | wxALL, 5
        );

        wxBoxSizer* generateRow =
            new wxBoxSizer(wxHORIZONTAL);

        countInput = addField(
            panel,
            generateRow,
            "Non-zero count:",
            "100"
        );

        addButton(panel, generateRow, "Generate", [this]() {
            generateVector();
        });

        layout->Add(
            generateRow, 0, wxEXPAND | wxALL, 5
        );

        vectorList = new wxListCtrl(
            panel,
            wxID_ANY,
            wxDefaultPosition,
            wxDefaultSize,
            wxLC_REPORT | wxLC_SINGLE_SEL
        );

        vectorList->InsertColumn(
            0, "Index", wxLIST_FORMAT_LEFT, 200
        );

        vectorList->InsertColumn(
            1, "Value", wxLIST_FORMAT_LEFT, 200
        );

        layout->Add(
            vectorList, 1, wxEXPAND | wxALL, 10
        );

        vectorInfo = new wxStaticText(
            panel, wxID_ANY, ""
        );

        layout->Add(vectorInfo, 0, wxALL, 10);

        panel->SetSizer(layout);
    }


    // ===== Вкладка File Manager =====

    void buildFilePanel(wxPanel* panel) {
        wxBoxSizer* layout =
            new wxBoxSizer(wxVERTICAL);

        layout->Add(
            new wxStaticText(
                panel,
                wxID_ANY,
                "Dense format: size followed by all values.\n"
                "Sparse format: size followed by index-value pairs."
            ),
            0, wxALL, 15
        );

        addButton(
            panel, layout,
            "Load Dense Vector", [this]() {
                loadFile(false);
            }
        );

        addButton(
            panel, layout,
            "Load Sparse Vector", [this]() {
                loadFile(true);
            }
        );

        addButton(
            panel, layout,
            "Save Sparse Vector", [this]() {
                saveFile();
            }
        );

        fileInfo = new wxStaticText(
            panel,
            wxID_ANY,
            "No file selected"
        );

        layout->Add(fileInfo, 0, wxALL, 15);

        panel->SetSizer(layout);
    }


    // ===== Вкладка Benchmark =====

    void buildBenchmarkPanel(wxPanel* panel) {
        wxBoxSizer* layout =
            new wxBoxSizer(wxVERTICAL);

        wxBoxSizer* controls =
            new wxBoxSizer(wxHORIZONTAL);

        benchmarkSizes = addField(
            panel,
            controls,
            "Sizes:",
            "1000 5000 10000 20000"
        );

        addButton(panel, controls, "Run", [this]() {
            startBenchmark();
        });

        addButton(panel, controls, "Export CSV", [this]() {
            exportCSV();
        });

        layout->Add(
            controls, 0, wxEXPAND | wxALL, 5
        );


        // НОВОЕ: кнопки бенчмарка по файлам

        wxBoxSizer* fileControls =
            new wxBoxSizer(wxHORIZONTAL);

        addButton(
            panel,
            fileControls,
            "Load Dense & Run",
            [this]() {
                startFileBenchmark(false);
            }
        );

        addButton(
            panel,
            fileControls,
            "Load Sparse & Run",
            [this]() {
                startFileBenchmark(true);
            }
        );

        layout->Add(
            fileControls, 0, wxEXPAND | wxALL, 5
        );

        benchmarkInfo = new wxStaticText(
            panel,
            wxID_ANY,
            "No benchmark results"
        );

        layout->Add(
            benchmarkInfo, 0, wxEXPAND | wxALL, 10
        );


        // Таблица результатов

        benchmarkList = new wxListCtrl(
            panel,
            wxID_ANY,
            wxDefaultPosition,
            wxDefaultSize,
            wxLC_REPORT
        );

        benchmarkList->InsertColumn(0, "Size");
        benchmarkList->InsertColumn(1, "Order");
        benchmarkList->InsertColumn(2, "AVL Build");
        benchmarkList->InsertColumn(3, "Array Build");
        benchmarkList->InsertColumn(4, "AVL Search");
        benchmarkList->InsertColumn(5, "Array Search");

        for (int i = 0; i < 6; i++) {
            benchmarkList->SetColumnWidth(i, 125);
        }

        layout->Add(
            benchmarkList, 1, wxEXPAND | wxALL, 10
        );


        // Настройки графика

        wxBoxSizer* graphControls =
            new wxBoxSizer(wxHORIZONTAL);

        orderChoice = new wxChoice(
            panel, wxID_ANY
        );

        orderChoice->Append("Ascending");
        orderChoice->Append("Descending");
        orderChoice->Append("Random");

        orderChoice->SetSelection(0);

        operationChoice = new wxChoice(
            panel, wxID_ANY
        );

        operationChoice->Append("Build");
        operationChoice->Append("Search");

        operationChoice->SetSelection(0);

        graphControls->Add(
            orderChoice, 0, wxALL, 5
        );

        graphControls->Add(
            operationChoice, 0, wxALL, 5
        );

        layout->Add(
            graphControls, 0, wxALL, 5
        );

        graph = new GraphPanel(panel);

        layout->Add(
            graph, 1, wxEXPAND | wxALL, 10
        );

        orderChoice->Bind(
            wxEVT_CHOICE,
            [this](wxCommandEvent&) {
                updateGraph();
            }
        );

        operationChoice->Bind(
            wxEVT_CHOICE,
            [this](wxCommandEvent&) {
                updateGraph();
            }
        );

        panel->SetSizer(layout);
    }


public:

    MainFrame()
        : wxFrame(
            nullptr,
            wxID_ANY,
            "Laboratory work 2 - Sparse Vector",
            wxDefaultPosition,
            wxSize(1000, 800)
        ),
        current(new SparseVector<int>(1000))
    {
        wxNotebook* notebook =
            new wxNotebook(this, wxID_ANY);

        wxPanel* vectorPanel =
            new wxPanel(notebook);

        wxPanel* filePanel =
            new wxPanel(notebook);

        wxPanel* benchmarkPanel =
            new wxPanel(notebook);

        buildVectorPanel(vectorPanel);
        buildFilePanel(filePanel);
        buildBenchmarkPanel(benchmarkPanel);

        notebook->AddPage(
            vectorPanel, "Sparse Vector"
        );

        notebook->AddPage(
            filePanel, "File Manager"
        );

        notebook->AddPage(
            benchmarkPanel, "Benchmark"
        );

        wxBoxSizer* layout =
            new wxBoxSizer(wxVERTICAL);

        layout->Add(notebook, 1, wxEXPAND);

        SetSizer(layout);

        SetMinSize(wxSize(800, 600));

        refreshVector();

        Centre();
    }
};

}
