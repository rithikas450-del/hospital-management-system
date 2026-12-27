#include <SDL2/SDL.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
using namespace std;

const int W = 800, H = 600;

SDL_Window* window = nullptr;
SDL_Renderer* renderer = nullptr;

struct Patient {
    int id;
    string name, age, phone, department;
};

struct Appointment {
    int id;
    string patient, doctor, date;
};

struct Field {
    string label, value;
    SDL_Rect rect;
};

vector<Patient> patients;
vector<Appointment> appointments;

vector<string> doctors = {
    "DR. RAJESH - GENERAL",
    "DR. ANITA - CARDIOLOGY",
    "DR. KUMAR - ORTHOPAEDICS",
    "DR. PRIYA - PEDIATRICS"
};

int page = 0;
int activeField = -1;

vector<Field> fields;

string message = "";

int consultation = 0;
int medicine = 0;
int room = 0;

string billPatient = "";

map<char, vector<string>> font = {
{'A',{"01110","10001","10001","11111","10001","10001","10001"}},
{'B',{"11110","10001","10001","11110","10001","10001","11110"}},
{'C',{"01111","10000","10000","10000","10000","10000","01111"}},
{'D',{"11110","10001","10001","10001","10001","10001","11110"}},
{'E',{"11111","10000","10000","11110","10000","10000","11111"}},
{'F',{"11111","10000","10000","11110","10000","10000","10000"}},
{'G',{"01111","10000","10000","10111","10001","10001","01111"}},
{'H',{"10001","10001","10001","11111","10001","10001","10001"}},
{'I',{"11111","00100","00100","00100","00100","00100","11111"}},
{'J',{"00111","00010","00010","00010","10010","10010","01100"}},
{'K',{"10001","10010","10100","11000","10100","10010","10001"}},
{'L',{"10000","10000","10000","10000","10000","10000","11111"}},
{'M',{"10001","11011","10101","10101","10001","10001","10001"}},
{'N',{"10001","11001","10101","10011","10001","10001","10001"}},
{'O',{"01110","10001","10001","10001","10001","10001","01110"}},
{'P',{"11110","10001","10001","11110","10000","10000","10000"}},
{'Q',{"01110","10001","10001","10001","10101","10010","01101"}},
{'R',{"11110","10001","10001","11110","10100","10010","10001"}},
{'S',{"01111","10000","10000","01110","00001","00001","11110"}},
{'T',{"11111","00100","00100","00100","00100","00100","00100"}},
{'U',{"10001","10001","10001","10001","10001","10001","01110"}},
{'V',{"10001","10001","10001","10001","10001","01010","00100"}},
{'W',{"10001","10001","10001","10101","10101","10101","01010"}},
{'X',{"10001","10001","01010","00100","01010","10001","10001"}},
{'Y',{"10001","10001","01010","00100","00100","00100","00100"}},
{'Z',{"11111","00001","00010","00100","01000","10000","11111"}},
{'0',{"01110","10001","10011","10101","11001","10001","01110"}},
{'1',{"00100","01100","00100","00100","00100","00100","01110"}},
{'2',{"01110","10001","00001","00010","00100","01000","11111"}},
{'3',{"11110","00001","00001","01110","00001","00001","11110"}},
{'4',{"00010","00110","01010","10010","11111","00010","00010"}},
{'5',{"11111","10000","10000","11110","00001","00001","11110"}},
{'6',{"01110","10000","10000","11110","10001","10001","01110"}},
{'7',{"11111","00001","00010","00100","01000","01000","01000"}},
{'8',{"01110","10001","10001","01110","10001","10001","01110"}},
{'9',{"01110","10001","10001","01111","00001","00001","01110"}},
{':',{"00000","00100","00100","00000","00100","00100","00000"}},
{'-',{"00000","00000","00000","11111","00000","00000","00000"}},
{'.',{"00000","00000","00000","00000","00000","00110","00110"}},
{'/',{"00001","00010","00010","00100","01000","01000","10000"}},
{' ',{"00000","00000","00000","00000","00000","00000","00000"}}
};

void color(int r, int g, int b) {
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
}

void drawText(string s, int x, int y, int scale = 2) {

    transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) {
            return (char)toupper(c);
        });

    for (char c : s) {

        auto it = font.find(c);

        if (it != font.end()) {

            for (int row = 0; row < 7; row++) {

                for (int col = 0; col < 5; col++) {

                    if (it->second[row][col] == '1') {

                        SDL_Rect p = {
                            x + col * scale,
                            y + row * scale,
                            scale,
                            scale
                        };

                        SDL_RenderFillRect(renderer, &p);
                    }
                }
            }
        }

        x += 6 * scale;
    }
}

void text(string s, int x, int y, int scale = 2,
          int r = 245, int g = 245, int b = 245) {

    color(r, g, b);
    drawText(s, x, y, scale);
}

void button(string label, int x, int y, int w, int h) {

    color(25, 105, 125);

    SDL_Rect r = {x, y, w, h};

    SDL_RenderFillRect(renderer, &r);

    color(220, 245, 250);
    SDL_RenderDrawRect(renderer, &r);

    int scale = 2;
    int tw = (int)label.size() * 6 * scale;

    text(label,
         x + (w - tw) / 2,
         y + (h - 14 * scale) / 2,
         scale);
}

bool inside(int x, int y, SDL_Rect r) {

    return x >= r.x &&
           x <= r.x + r.w &&
           y >= r.y &&
           y <= r.y + r.h;
}

// LOAD SAVED RECORDS

void loadData() {

    patients.clear();

    ifstream p("patients.txt");

    string line;

    while (getline(p, line)) {

        stringstream ss(line);

        Patient a;
        string id;

        getline(ss, id, '|');
        getline(ss, a.name, '|');
        getline(ss, a.age, '|');
        getline(ss, a.phone, '|');
        getline(ss, a.department);

        if (!id.empty()) {
            a.id = stoi(id);
            patients.push_back(a);
        }
    }

    appointments.clear();

    ifstream ap("appointments.txt");

    while (getline(ap, line)) {

        stringstream ss(line);

        Appointment a;
        string id;

        getline(ss, id, '|');
        getline(ss, a.patient, '|');
        getline(ss, a.doctor, '|');
        getline(ss, a.date);

        if (!id.empty()) {
            a.id = stoi(id);
            appointments.push_back(a);
        }
    }
}

// SAVE PATIENT

void savePatient(const Patient& p) {

    ofstream f("patients.txt", ios::app);

    f << p.id << "|"
      << p.name << "|"
      << p.age << "|"
      << p.phone << "|"
      << p.department << "\n";
}

// SAVE APPOINTMENT

void saveAppointment(const Appointment& a) {

    ofstream f("appointments.txt", ios::app);

    f << a.id << "|"
      << a.patient << "|"
      << a.doctor << "|"
      << a.date << "\n";
}

// COMMON HEADING

void heading(string s) {

    color(12, 35, 48);

    SDL_Rect bg = {0, 0, W, H};

    SDL_RenderFillRect(renderer, &bg);

    text(s, 35, 35, 3, 100, 240, 230);

    color(70, 130, 145);

    SDL_Rect line = {30, 75, 740, 2};

    SDL_RenderFillRect(renderer, &line);
}

// FORM INPUT FIELDS

void setupFields(vector<string> labels) {

    fields.clear();

    activeField = 0;

    for (int i = 0; i < (int)labels.size(); i++) {

        fields.push_back({
            labels[i],
            "",
            {70, 115 + i * 75, 650, 48}
        });
    }
}

void drawFields() {

    for (int i = 0; i < (int)fields.size(); i++) {

        text(fields[i].label, 70, 95 + i * 75,
             2, 200, 225, 230);

        color(
            i == activeField ? 80 : 45,
            i == activeField ? 210 : 90,
            i == activeField ? 190 : 110
        );

        SDL_RenderDrawRect(renderer, &fields[i].rect);

        text(fields[i].value,
             fields[i].rect.x + 10,
             fields[i].rect.y + 15,
             2);
    }
}

// DASHBOARD

void dashboard() {

    heading("HOSPITAL MANAGEMENT");

    text("SELECT A MODULE", 285, 100, 2, 190, 220, 230);

    button("PATIENT MANAGEMENT", 210, 150, 380, 55);

    button("DOCTOR MANAGEMENT", 210, 225, 380, 55);

    button("APPOINTMENT MANAGEMENT", 210, 300, 380, 55);

    button("BILLING MANAGEMENT", 210, 375, 380, 55);

    button("EXIT", 310, 470, 180, 55);
}

// PATIENT RECORDS

void patientList() {

    heading("PATIENT RECORDS");

    int y = 105;

    if (patients.empty()) {

        text("NO PATIENT RECORDS FOUND",
             70, y, 2, 255, 210, 120);
    }

    for (int i = 0;
         i < (int)patients.size() && i < 5;
         i++) {

        string s =
            to_string(patients[i].id) + " " +
            patients[i].name +
            " AGE " + patients[i].age;

        text(s, 55, y, 2);

        y += 65;

        text("PHONE " + patients[i].phone +
             " " + patients[i].department,
             75, y, 1, 180, 220, 225);

        y += 35;
    }

    button("ADD PATIENT", 70, 500, 220, 55);

    button("BACK", 570, 500, 160, 55);
}

// DOCTOR DETAILS

void doctorList() {

    heading("DOCTOR MANAGEMENT");

    for (int i = 0; i < (int)doctors.size(); i++) {

        color(30, 85, 105);

        SDL_Rect r = {
            65,
            110 + i * 85,
            670,
            65
        };

        SDL_RenderFillRect(renderer, &r);

        text(doctors[i], 90, 135 + i * 85, 2);
    }

    button("BACK", 570, 500, 160, 55);
}

// APPOINTMENT DETAILS

void appointmentList() {

    heading("APPOINTMENTS");

    int y = 105;

    if (appointments.empty()) {

        text("NO APPOINTMENTS FOUND",
             70, y, 2, 255, 210, 120);
    }

    for (int i = 0;
         i < (int)appointments.size() && i < 4;
         i++) {

        text(
            "ID " + to_string(appointments[i].id) +
            " PATIENT " + appointments[i].patient,
            55, y, 2
        );

        text(
            "DOCTOR " + appointments[i].doctor +
            " DATE " + appointments[i].date,
            75, y + 28, 1, 180, 220, 225
        );

        y += 85;
    }

    button("BOOK APPOINTMENT", 60, 500, 260, 55);

    button("BACK", 570, 500, 160, 55);
}

// BILLING DETAILS

void billingScreen() {

    heading("PATIENT BILLING");

    text("PATIENT: " + billPatient, 70, 115, 2);

    text("CONSULTATION: " + to_string(consultation),
         70, 175, 2);

    text("MEDICINES: " + to_string(medicine),
         70, 225, 2);

    text("ROOM CHARGES: " + to_string(room),
         70, 275, 2);

    text(
        "TOTAL BILL: " +
        to_string(consultation + medicine + room),
        70, 350, 3, 100, 240, 170
    );

    button("NEW BILL", 70, 450, 190, 55);

    button("BACK", 570, 500, 160, 55);
}

// START PATIENT FORM

void startPatientForm() {

    setupFields({
        "PATIENT NAME",
        "AGE",
        "PHONE NUMBER",
        "DEPARTMENT"
    });

    page = 2;
    message = "";
    SDL_StartTextInput();
}

// START APPOINTMENT FORM

void startAppointmentForm() {

    setupFields({
        "PATIENT NAME",
        "DOCTOR NAME",
        "DATE DD-MM-YYYY"
    });

    page = 5;
    message = "";
}

// START BILLING FORM

void startBillingForm() {

    setupFields({
        "PATIENT NAME",
        "CONSULTATION FEE",
        "MEDICINE CHARGES",
        "ROOM CHARGES"
    });

    page = 6;
    message = "";
}

// DRAW INPUT FORM

void drawForm(string title) {

    heading(title);

    drawFields();

    button("SAVE", 100, 465, 180, 55);

    button("BACK", 520, 465, 180, 55);

    if (!message.empty()) {

        text(message, 90, 540, 1, 255, 220, 120);
    }
}

// SELECT SCREEN

void draw() {

    if (page == 0)
        dashboard();

    else if (page == 1)
        patientList();

    else if (page == 2)
        drawForm("ADD PATIENT DETAILS");

    else if (page == 3)
        doctorList();

    else if (page == 4)
        appointmentList();

    else if (page == 5)
        drawForm("BOOK APPOINTMENT");

    else if (page == 6)
        drawForm("CREATE PATIENT BILL");

    else if (page == 7)
        billingScreen();
}

// SAVE FORM DETAILS

void saveCurrentForm() {

    if (page == 2) {

        if (fields[0].value.empty() ||
            fields[1].value.empty() ||
            fields[2].value.empty()) {

            message = "PLEASE ENTER NAME AGE AND PHONE";
            return;
        }

        Patient p;

        p.id = patients.empty() ? 1 :
               patients.back().id + 1;

        p.name = fields[0].value;
        p.age = fields[1].value;
        p.phone = fields[2].value;
        p.department = fields[3].value;

        savePatient(p);

        patients.push_back(p);

        message = "PATIENT SAVED";
    }

    else if (page == 5) {

        if (fields[0].value.empty() ||
            fields[1].value.empty() ||
            fields[2].value.empty()) {

            message = "PLEASE COMPLETE ALL FIELDS";
            return;
        }

        Appointment a;

        a.id = appointments.empty() ? 1 :
               appointments.back().id + 1;

        a.patient = fields[0].value;
        a.doctor = fields[1].value;
        a.date = fields[2].value;

        saveAppointment(a);

        appointments.push_back(a);

        message = "APPOINTMENT SAVED";
    }

    else if (page == 6) {

        if (fields[0].value.empty()) {

            message = "ENTER PATIENT NAME";
            return;
        }

        try {

            billPatient = fields[0].value;

            consultation = stoi(
                fields[1].value.empty() ? "0" : fields[1].value
            );

            medicine = stoi(
                fields[2].value.empty() ? "0" : fields[2].value
            );

            room = stoi(
                fields[3].value.empty() ? "0" : fields[3].value
            );

            if (consultation < 0 ||
                medicine < 0 ||
                room < 0) {

                message = "CHARGES CANNOT BE NEGATIVE";
                return;
            }

            page = 7;
            message = "";
        }

        catch (...) {

            message = "ENTER CHARGES AS WHOLE NUMBERS";
        }
    }
}

// MAIN FUNCTION

int main(int argc, char* argv[]) {

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {

        cout << "SDL could not initialize: "
             << SDL_GetError() << endl;

        return 1;
    }

    window = SDL_CreateWindow(
        "Hospital Management System",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        W, H,
        SDL_WINDOW_SHOWN
    );

    if (!window) {

        cout << SDL_GetError() << endl;

        SDL_Quit();

        return 1;
    }

    renderer = SDL_CreateRenderer(
        window, -1,
        SDL_RENDERER_ACCELERATED
    );

    if (!renderer) {

        renderer = SDL_CreateRenderer(
            window, -1,
            SDL_RENDERER_SOFTWARE
        );
    }

    if (!renderer) {

        cout << SDL_GetError() << endl;

        SDL_DestroyWindow(window);
        SDL_Quit();

        return 1;
    }

    SDL_StartTextInput();

    loadData();

    bool running = true;

    SDL_Event event;

    while (running) {

        while (SDL_PollEvent(&event)) {

            if (event.type == SDL_QUIT) {
                running = false;
            }

            // KEYBOARD TEXT INPUT

            if (event.type == SDL_TEXTINPUT &&
                (page == 2 || page == 5 || page == 6) &&
                activeField >= 0) {

                fields[activeField].value += event.text.text;
            }

            // BACKSPACE

            if (event.type == SDL_KEYDOWN &&
                event.key.keysym.sym == SDLK_BACKSPACE &&
                (page == 2 || page == 5 || page == 6) &&
                activeField >= 0) {

                if (!fields[activeField].value.empty()) {

                    fields[activeField].value.pop_back();
                }
            }

            // MOUSE INPUT

            if (event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.button == SDL_BUTTON_LEFT) {

                int x = event.button.x;
                int y = event.button.y;

                // DASHBOARD

                if (page == 0) {

                    if (y >= 150 && y <= 205)
                        page = 1;

                    else if (y >= 225 && y <= 280)
                        page = 3;

                    else if (y >= 300 && y <= 355)
                        page = 4;

                    else if (y >= 375 && y <= 430)
                        startBillingForm();

                    else if (y >= 470 && y <= 525)
                        running = false;
                }

                // PATIENT LIST

                else if (page == 1) {

                    if (y >= 500 && x < 320)
                        startPatientForm();

                    else if (y >= 500)
                        page = 0;
                }

                // DOCTOR LIST

                else if (page == 3) {

                    if (y >= 500)
                        page = 0;
                }

                // APPOINTMENT LIST

                else if (page == 4) {

                    if (y >= 500 && x < 340)
                        startAppointmentForm();

                    else if (y >= 500)
                        page = 0;
                }

                // INPUT FORMS

                else if (page == 2 ||
                         page == 5 ||
                         page == 6) {

                    bool hit = false;

                    for (int i = 0;
                         i < (int)fields.size();
                         i++) {

                        if (inside(x, y, fields[i].rect)) {

                            activeField = i;
                            hit = true;
                        }
                    }

                    if (!hit && y >= 465 && y <= 520) {

                        if (x >= 100 && x <= 280) {

                            saveCurrentForm();
                        }

                        else if (x >= 520 && x <= 700) {

                            page = (page == 2 ? 1 :
                                   (page == 5 ? 4 : 0));

                            message = "";
                        }
                    }
                }

                // BILLING RESULT

                else if (page == 7) {

                    if (y >= 450 && y <= 510 && x <= 260)
                        startBillingForm();

                    else if (y >= 500)
                        page = 0;
                }
            }
        }

        color(12, 35, 48);

        SDL_RenderClear(renderer);

        draw();

        SDL_RenderPresent(renderer);

        SDL_Delay(16);
    }

    SDL_StopTextInput();

    SDL_DestroyRenderer(renderer);

    SDL_DestroyWindow(window);

    SDL_Quit();

    return 0;
}

