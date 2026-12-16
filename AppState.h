#pragma once
// AppState: ข้อมูลที่ทั้งสามฟอร์มใช้ร่วมกัน (ค่าตั้ง ผลล่าสุด ประวัติ)
// ฟอร์มสื่อสารกันผ่าน event ของคลาสนี้ ไม่เรียกหากันโดยตรง

#include "OpenCvIncludes.h"
#include "MarblingAnalyzer.h"

namespace MarblingApp {

    using namespace System;
    using namespace System::Collections::Generic;

    // ผลการวัดหนึ่งครั้งที่ผู้ใช้กดบันทึก
    public ref class HistoryEntry {
    public:
        String^ Name;
        DateTime Time;
        double FatPercent;
        int Grade;
        int FleckCount;
        double MeanFleckPercent;
        double FineIndex;
        double Uniformity;
        double GlarePercent;
    };

    public ref class AppState {
    internal:
        marbling::Settings* settings;   // ค่าตั้ง (ฟอร์มตั้งค่าแก้, ฟอร์มหลักอ่าน)
        marbling::Result* result;       // ผลล่าสุด (ฟอร์มหลักเขียน, ฟอร์มผลอ่าน)

    public:
        List<HistoryEntry^>^ History;
        String^ CurrentName;            // ชื่อภาพที่กำลังวิเคราะห์

        event EventHandler^ SettingsChanged;
        event EventHandler^ ResultChanged;
        event EventHandler^ HistoryChanged;

        AppState() {
            settings = new marbling::Settings();
            result = new marbling::Result();
            History = gcnew List<HistoryEntry^>();
            CurrentName = L"";
        }
        ~AppState() { this->!AppState(); }
        !AppState() {
            delete settings; settings = nullptr;
            delete result; result = nullptr;
        }

        void RaiseSettingsChanged() { SettingsChanged(this, EventArgs::Empty); }
        void RaiseResultChanged() { ResultChanged(this, EventArgs::Empty); }
        void RaiseHistoryChanged() { HistoryChanged(this, EventArgs::Empty); }

        static String^ GradeText(int grade) {
            switch (grade) {
            case 1: return L"น้อยมาก";
            case 2: return L"น้อย";
            case 3: return L"ปานกลาง";
            case 4: return L"มาก";
            case 5: return L"มากที่สุด";
            default: return L"-";
            }
        }
    };
}
