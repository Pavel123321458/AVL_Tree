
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
#include <cmath>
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
        int right = width - 25;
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
            dc.DrawText("Run benchmark to display graph", 20, 20);
            return;
        }

        if (maxTime == 0) maxTime = 1;

        maxTime *= 1.1;

        // Сетка и подписи осей

        for (int i = 0; i <= 4; i++) {
            int y = bottom - (bottom - top) * i / 4;

            dc.SetPen(wxPen(wxColour(220, 220, 220)));
            dc.DrawLine(left, y, right, y);

            dc.DrawText(
                wxString::Format("%.3f", maxTime * i / 4),
                5, y - 8
            );
        }

        dc.SetPen(wxPen(*wxBLACK));
        dc.DrawLine(left, top, left, bottom);
        dc.DrawLine(left, bottom, right, bottom);

        dc.DrawText("Time (ms)", 5, 8);
        dc.DrawText("Elements", right - 65, bottom + 22);

        for (int i = 0; i <= 4; i++) {
            int x = left + (right - left) * i / 4;

            dc.DrawText(
                wxString::Format("%d", maxSize * i / 4),
                x - 12, bottom + 5
            );
        }

        // Две линии: AVL и массив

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
                    time = search ? p.treeSearch : p.treeBuild;
                } else {
                    time = search ? p.arraySearch : p.arrayBuild;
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

                dc.DrawCircle(x, y, 3);

                prevX = x;
                prevY = y;
                first = false;
            }
        }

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

    UnqPtr<SparseVector<double>> current; // A
    UnqPtr<SparseVector<double>> second;  // B

    wxChoice* vectorChoice;
    wxTextCtrl* scalarInput;
    wxListCtrl* secondVectorList;
    wxStaticText* secondVectorInfo;
    wxStaticText* mathInfo;

    wxTextCtrl* sizeInput;
    wxTextCtrl* indexInput;
    wxTextCtrl* valueInput;
    wxTextCtrl* countInput;

    wxListCtrl* vectorList;
    wxStaticText* vectorInfo;
    wxStaticText* fileInfo;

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

    double readDouble(wxTextCtrl* field) {
        double value;

        if (!field->GetValue().ToDouble(&value) ||
            !std::isfinite(value)) {
            throw std::invalid_argument("Invalid number");
        }

        return value;
    }

    UnqPtr<SparseVector<double>>& activeVector() {
        return vectorChoice->GetSelection() == 1 ? second : current;
    }

    wxString activeVectorName() const {
        return vectorChoice->GetSelection() == 1 ? "B" : "A";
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


    // ===== Обновление вектора =====

    void refreshVectorList(
        const SparseVector<double>& vector,
        wxListCtrl* list,
        wxStaticText* info,
        const wxString& name)
    {
        list->DeleteAllItems();

        int row = 0;

        vector.for_each([&](const Entry<double>& entry) {
            if (row >= 2000) return;

            list->InsertItem(
                row,
                wxString::Format("%d", entry.index)
            );

            list->SetItem(
                row, 1,
                wxString::Format("%.12g", entry.value)
            );

            row++;
        });

        wxString label = name + wxString::Format(
            " | Size: %d | Non-zero: %d",
            vector.getSize(),
            vector.getNonZeroCount()
        );

        if (vector.getNonZeroCount() > 2000) {
            label += " | First 2000";
        }

        info->SetLabel(label);
    }

    void refreshVector() {
        refreshVectorList(*current, vectorList, vectorInfo, "A");
        refreshVectorList(*second, secondVectorList, secondVectorInfo, "B");

        sizeInput->SetValue(
            wxString::Format("%d", activeVector()->getSize())
        );
    }

    void createVector() {
        int size = readInt(sizeInput);

        activeVector().reset(new SparseVector<double>(size));

        refreshVector();
    }

    void setValue() {
        int index = readInt(indexInput);
        double value = readDouble(valueInput);

        activeVector()->set(index, value);

        refreshVector();
    }

    void getValue() {
        int index = readInt(indexInput);
        double value = activeVector()->get(index);

        valueInput->SetValue(
            wxString::Format("%.17g", value)
        );

        wxMessageBox(
            wxString::Format("Value: %.12g", value),
            "Search result",
            wxOK,
            this
        );
    }

    void removeValue() {
        int index = readInt(indexInput);

        activeVector()->set(index, 0.0);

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

        UnqPtr<SparseVector<double>> generated(
            new SparseVector<double>(size)
        );

        std::mt19937 generator(std::random_device{}());
        std::uniform_int_distribution<int> values(1, 1000);

        // Генерация уникальных случайных индексов.
        for (int i = size - count; i < size; i++) {
            std::uniform_int_distribution<int> indices(0, i);

            int index = indices(generator);

            if (generated->get(index) != 0) {
                index = i;
            }

            generated->set(index, values(generator));
        }

        activeVector() = std::move(generated);

        refreshVector();
    }

    // ===== Математические операции =====

    void addVectors() {
        current.reset(new SparseVector<double>(current->add(*second)));

        vectorChoice->SetSelection(0);
        refreshVector();
        mathInfo->SetLabel("Last operation: A = A + B");
    }

    void subtractVectors() {
        current.reset(new SparseVector<double>(current->subtract(*second)));

        vectorChoice->SetSelection(0);
        refreshVector();
        mathInfo->SetLabel("Last operation: A = A - B");
    }

    void multiplyVector() {
        double scalar = readDouble(scalarInput);
        auto& vector = activeVector();

        vector.reset(new SparseVector<double>(vector->multiply(scalar)));

        refreshVector();
        mathInfo->SetLabel(
            wxString("Last operation: ") + activeVectorName() +
            wxString::Format(" multiplied by %.12g", scalar)
        );
    }

    void dotVectors() {
        double result = current->dot(*second);

        mathInfo->SetLabel(
            wxString::Format("A dot B = %.12g", result)
        );
    }

    void vectorNorm() {
        double result = activeVector()->norm();

        mathInfo->SetLabel(
            wxString("Length of ") + activeVectorName() +
            wxString::Format(" = %.12g", result)
        );
    }

    void normalizeVector() {
        auto& vector = activeVector();

        vector.reset(new SparseVector<double>(vector->normalize()));

        refreshVector();
        mathInfo->SetLabel(
            wxString("Last operation: normalized ") + activeVectorName()
        );
    }


    // ===== Работа с файлами =====

    void loadFile(bool sparse) {
        wxFileDialog dialog(
            this,
            "Open vector",
            "",
            "",
            "Text files (*.txt)|*.txt|All files (*.*)|*.*",
            wxFD_OPEN | wxFD_FILE_MUST_EXIST
        );

        if (dialog.ShowModal() != wxID_OK) return;

        std::string path = std::string(dialog.GetPath().ToUTF8().data());

        if (sparse) {
            activeVector().reset(
                new SparseVector<double>(
                    FileManager<double>::loadSparse(path)
                )
            );
        } else {
            activeVector().reset(
                new SparseVector<double>(
                    FileManager<double>::load(path)
                )
            );
        }

        refreshVector();

        fileInfo->SetLabel(
            wxString("Loaded into ") + activeVectorName() + ": " + dialog.GetPath()
        );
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

        FileManager<double>::save(
            *activeVector(),
            std::string(dialog.GetPath().ToUTF8().data())
        );

        fileInfo->SetLabel(
            wxString("Saved vector ") + activeVectorName() + ": " + dialog.GetPath()
        );
    }


    // ===== Бенчмарк =====

    void updateGraph() {
        graph->setMode(
            orderChoice->GetSelection(),
            operationChoice->GetSelection() == 1
        );
    }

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

        showBenchmarkResults();
    }

    void showBenchmarkResults() {
        benchmarkList->DeleteAllItems();

        DynamicArray<BenchmarkPoint> points(0);

        std::istringstream input(csvData);
        std::string line;

        // Пропускаем заголовок CSV
        std::getline(input, line);

        int row = 0;

        while (std::getline(input, line)) {
            std::replace(line.begin(), line.end(), ',', ' ');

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
                row, wxString::Format("%d", point.size)
            );

            benchmarkList->SetItem(
                row, 1, wxString::FromUTF8(order.c_str())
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

    void exportCSV() {
        if (csvData.empty()) {
            throw std::runtime_error("Run benchmark first");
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

        std::ofstream file(
            std::string(dialog.GetPath().ToUTF8().data())
        );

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
        wxBoxSizer* layout = new wxBoxSizer(wxVERTICAL);

        wxBoxSizer* selectRow = new wxBoxSizer(wxHORIZONTAL);

        selectRow->Add(
            new wxStaticText(panel, wxID_ANY, "Edit vector:"),
            0, wxALL | wxALIGN_CENTER_VERTICAL, 5
        );

        vectorChoice = new wxChoice(panel, wxID_ANY);
        vectorChoice->Append("A");
        vectorChoice->Append("B");
        vectorChoice->SetSelection(0);

        selectRow->Add(vectorChoice, 0, wxALL, 5);
        selectRow->Add(
            new wxStaticText(
                panel, wxID_ANY,
                "Create, Set, Get, Generate and file operations use the selected vector."
            ),
            1, wxALL | wxALIGN_CENTER_VERTICAL, 5
        );

        layout->Add(selectRow, 0, wxEXPAND | wxALL, 5);

        wxBoxSizer* createRow = new wxBoxSizer(wxHORIZONTAL);

        sizeInput = addField(
            panel, createRow, "Vector size:", "1000"
        );

        addButton(panel, createRow, "Create", [this]() {
            createVector();
        });

        layout->Add(createRow, 0, wxEXPAND | wxALL, 5);

        wxBoxSizer* editRow = new wxBoxSizer(wxHORIZONTAL);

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

        layout->Add(editRow, 0, wxEXPAND | wxALL, 5);

        wxBoxSizer* generateRow =
            new wxBoxSizer(wxHORIZONTAL);

        countInput = addField(
            panel, generateRow, "Non-zero count:", "100"
        );

        addButton(panel, generateRow, "Generate", [this]() {
            generateVector();
        });

        layout->Add(generateRow, 0, wxEXPAND | wxALL, 5);

        // A и B отображаются одновременно.
        wxBoxSizer* vectorsRow = new wxBoxSizer(wxHORIZONTAL);
        wxBoxSizer* left = new wxBoxSizer(wxVERTICAL);
        wxBoxSizer* right = new wxBoxSizer(wxVERTICAL);

        vectorInfo = new wxStaticText(panel, wxID_ANY, "");
        secondVectorInfo = new wxStaticText(panel, wxID_ANY, "");

        vectorList = new wxListCtrl(
            panel, wxID_ANY, wxDefaultPosition, wxDefaultSize,
            wxLC_REPORT | wxLC_SINGLE_SEL
        );
        secondVectorList = new wxListCtrl(
            panel, wxID_ANY, wxDefaultPosition, wxDefaultSize,
            wxLC_REPORT | wxLC_SINGLE_SEL
        );

        vectorList->InsertColumn(0, "Index", wxLIST_FORMAT_LEFT, 100);
        vectorList->InsertColumn(1, "Value", wxLIST_FORMAT_LEFT, 200);
        secondVectorList->InsertColumn(0, "Index", wxLIST_FORMAT_LEFT, 100);
        secondVectorList->InsertColumn(1, "Value", wxLIST_FORMAT_LEFT, 200);

        left->Add(vectorInfo, 0, wxALL, 5);
        left->Add(vectorList, 1, wxEXPAND | wxALL, 5);
        right->Add(secondVectorInfo, 0, wxALL, 5);
        right->Add(secondVectorList, 1, wxEXPAND | wxALL, 5);

        vectorsRow->Add(left, 1, wxEXPAND | wxALL, 5);
        vectorsRow->Add(right, 1, wxEXPAND | wxALL, 5);

        layout->Add(vectorsRow, 1, wxEXPAND | wxALL, 5);

        // Бинарные операции: результат сложения и вычитания заменяет A.
        wxBoxSizer* binaryRow = new wxBoxSizer(wxHORIZONTAL);

        addButton(panel, binaryRow, "A = A + B", [this]() {
            addVectors();
        });
        addButton(panel, binaryRow, "A = A - B", [this]() {
            subtractVectors();
        });
        addButton(panel, binaryRow, "A dot B", [this]() {
            dotVectors();
        });

        layout->Add(binaryRow, 0, wxEXPAND | wxALL, 5);

        // Унарные операции применяются к выбранному вектору.
        wxBoxSizer* unaryRow = new wxBoxSizer(wxHORIZONTAL);

        scalarInput = addField(panel, unaryRow, "Scalar:", "1");

        addButton(panel, unaryRow, "Multiply selected", [this]() {
            multiplyVector();
        });
        addButton(panel, unaryRow, "Length", [this]() {
            vectorNorm();
        });
        addButton(panel, unaryRow, "Normalize selected", [this]() {
            normalizeVector();
        });

        layout->Add(unaryRow, 0, wxEXPAND | wxALL, 5);

        mathInfo = new wxStaticText(
            panel, wxID_ANY, "No mathematical operation performed"
        );
        layout->Add(mathInfo, 0, wxALL, 10);

        vectorChoice->Bind(
            wxEVT_CHOICE,
            [this](wxCommandEvent&) {
                refreshVector();
            }
        );

        panel->SetSizer(layout);
    }


    // ===== Вкладка File Manager =====

    void buildFilePanel(wxPanel* panel) {
        wxBoxSizer* layout = new wxBoxSizer(wxVERTICAL);

        layout->Add(
            new wxStaticText(
                panel,
                wxID_ANY,
                "Dense format: size followed by all values.\n"
                "Sparse format: size followed by index-value pairs.\n"
                "Load and save use vector A or B selected on the Sparse Vector tab."
            ),
            0, wxALL, 15
        );

        addButton(panel, layout, "Load Dense Vector", [this]() {
            loadFile(false);
        });

        addButton(panel, layout, "Load Sparse Vector", [this]() {
            loadFile(true);
        });

        addButton(panel, layout, "Save Sparse Vector", [this]() {
            saveFile();
        });

        fileInfo = new wxStaticText(
            panel, wxID_ANY, "No file selected"
        );

        layout->Add(fileInfo, 0, wxALL, 15);

        panel->SetSizer(layout);
    }


    // ===== Вкладка Benchmark =====

    void buildBenchmarkPanel(wxPanel* panel) {
        wxBoxSizer* layout = new wxBoxSizer(wxVERTICAL);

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

        layout->Add(controls, 0, wxEXPAND | wxALL, 5);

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

        wxBoxSizer* graphControls =
            new wxBoxSizer(wxHORIZONTAL);

        orderChoice = new wxChoice(panel, wxID_ANY);

        orderChoice->Append("Ascending");
        orderChoice->Append("Descending");
        orderChoice->Append("Random");
        orderChoice->SetSelection(0);

        operationChoice = new wxChoice(panel, wxID_ANY);

        operationChoice->Append("Build");
        operationChoice->Append("Search");
        operationChoice->SetSelection(0);

        graphControls->Add(orderChoice, 0, wxALL, 5);
        graphControls->Add(operationChoice, 0, wxALL, 5);

        layout->Add(graphControls, 0, wxALL, 5);

        graph = new GraphPanel(panel);

        layout->Add(graph, 1, wxEXPAND | wxALL, 10);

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
        current(new SparseVector<double>(1000)),
        second(new SparseVector<double>(1000))
    {
        wxNotebook* notebook =
            new wxNotebook(this, wxID_ANY);

        wxPanel* vectorPanel = new wxPanel(notebook);
        wxPanel* filePanel = new wxPanel(notebook);
        wxPanel* benchmarkPanel = new wxPanel(notebook);

        buildVectorPanel(vectorPanel);
        buildFilePanel(filePanel);
        buildBenchmarkPanel(benchmarkPanel);

        notebook->AddPage(vectorPanel, "Sparse Vector");
        notebook->AddPage(filePanel, "File Manager");
        notebook->AddPage(benchmarkPanel, "Benchmark");

        wxBoxSizer* layout = new wxBoxSizer(wxVERTICAL);

        layout->Add(notebook, 1, wxEXPAND);

        SetSizer(layout);
        SetMinSize(wxSize(800, 600));

        refreshVector();

        Centre();
    }
};

}
