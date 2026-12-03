#include "MainFrame.h"

class MyApp : public wxApp {
public:
    bool OnInit() override {
        my_labs::MainFrame* window = new my_labs::MainFrame();

        window->Show(true);

        return true;
    }
};

wxIMPLEMENT_APP(MyApp);