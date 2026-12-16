#pragma once
// SettingsForm (ฟอร์ม 3): ปรับค่าเกณฑ์ ช่วงเกรด ดูประวัติ และบันทึกเป็นไฟล์ CSV
// ทุกครั้งที่ปรับค่า ฟอร์มหลักจะวิเคราะห์ใหม่ทันที

#include "AppState.h"

namespace MarblingApp {

    using namespace System;
    using namespace System::Drawing;
    using namespace System::Windows::Forms;

    public ref class SettingsForm : public Form {
    public:
        SettingsForm(AppState^ appState) {
            state = appState;
            loading = true;
            InitializeComponent();
            LoadFromSettings();
            loading = false;
            state->HistoryChanged += gcnew EventHandler(this, &SettingsForm::OnHistoryChanged);
            RefreshHistory();
        }

    private:
        AppState^ state;
        bool loading;
        // ลำดับแถบเลื่อน: 0 ความไว, 1 แสงสะท้อน V, 2 แสงสะท้อน S, 3 ตัวกรอง, 4 ขนาดเกล็ดเล็กสุด
        cli::array<TrackBar^>^ bars;
        cli::array<Label^>^ valueLabels;
        cli::array<NumericUpDown^>^ limits;
        Label^ lblWarn;
        DataGridView^ grid;

        void InitializeComponent() {
            this->Text = L"ฟอร์ม 3: ตั้งค่าและบันทึกผล";
            this->ClientSize = System::Drawing::Size(700, 650);
            this->Font = gcnew System::Drawing::Font(L"Leelawadee UI", 9.75f);
            this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::None;
            this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedSingle;
            this->MaximizeBox = false;
            this->StartPosition = FormStartPosition::Manual;
            this->Location = Point(120, 90);

            // ----- กลุ่ม 1: การแยกไขมัน -----
            GroupBox^ gbSeg = gcnew GroupBox();
            gbSeg->Text = L"การแยกไขมัน";
            gbSeg->Location = Point(12, 8);
            gbSeg->Size = System::Drawing::Size(676, 226);

            cli::array<String^>^ names = gcnew cli::array<String^> {
                L"ความไวในการนับเป็นไขมัน",
                L"แสงสะท้อน: ความสว่างขั้นต่ำ (V)",
                L"แสงสะท้อน: ความอิ่มสีสูงสุด (S)",
                L"ขนาดตัวกรองจุดรบกวน",
                L"ขนาดเกล็ดเล็กสุดที่นับ (พิกเซล)"
            };
            cli::array<int>^ mins = gcnew cli::array<int> { 0, 200, 0, 0, 1 };
            cli::array<int>^ maxs = gcnew cli::array<int> { 100, 255, 80, 4, 100 };
            bars = gcnew cli::array<TrackBar^>(5);
            valueLabels = gcnew cli::array<Label^>(5);
            for (int i = 0; i < 5; ++i) {
                int y = 28 + i * 32;
                Label^ name = gcnew Label();
                name->Text = names[i];
                name->Location = Point(12, y);
                name->Size = System::Drawing::Size(230, 22);

                TrackBar^ bar = gcnew TrackBar();
                bar->AutoSize = false;
                bar->Location = Point(245, y - 4);
                bar->Size = System::Drawing::Size(340, 28);
                bar->Minimum = mins[i];
                bar->Maximum = maxs[i];
                bar->TickStyle = TickStyle::None;
                bar->ValueChanged += gcnew EventHandler(this, &SettingsForm::OnBarChanged);

                Label^ value = gcnew Label();
                value->Location = Point(592, y);
                value->Size = System::Drawing::Size(70, 22);

                bars[i] = bar;
                valueLabels[i] = value;
                gbSeg->Controls->Add(name);
                gbSeg->Controls->Add(bar);
                gbSeg->Controls->Add(value);
            }
            Button^ btnDefault = gcnew Button();
            btnDefault->Text = L"คืนค่าเริ่มต้น";
            btnDefault->Location = Point(12, 188);
            btnDefault->Size = System::Drawing::Size(120, 30);
            btnDefault->Click += gcnew EventHandler(this, &SettingsForm::btnDefault_Click);
            gbSeg->Controls->Add(btnDefault);

            // ----- กลุ่ม 2: ช่วงเกรด -----
            GroupBox^ gbGrade = gcnew GroupBox();
            gbGrade->Text = L"ช่วงเกรด: % ไขมันแทรกขั้นต่ำของแต่ละเกรด (เกณฑ์ของกลุ่ม ยังไม่ได้เทียบมาตรฐาน)";
            gbGrade->Location = Point(12, 242);
            gbGrade->Size = System::Drawing::Size(676, 86);
            limits = gcnew cli::array<NumericUpDown^>(4);
            for (int i = 0; i < 4; ++i) {
                Label^ name = gcnew Label();
                name->Text = String::Format(L"เกรด {0}", i + 2);
                name->Location = Point(12 + i * 165, 30);
                name->Size = System::Drawing::Size(55, 22);

                NumericUpDown^ num = gcnew NumericUpDown();
                num->Location = Point(68 + i * 165, 27);
                num->Size = System::Drawing::Size(80, 25);
                num->DecimalPlaces = 1;
                num->Increment = Decimal(0.5);
                num->Minimum = Decimal(0.1);
                num->Maximum = Decimal(90);
                num->ValueChanged += gcnew EventHandler(this, &SettingsForm::OnLimitChanged);
                limits[i] = num;
                gbGrade->Controls->Add(name);
                gbGrade->Controls->Add(num);
            }
            lblWarn = gcnew Label();
            lblWarn->Location = Point(12, 58);
            lblWarn->Size = System::Drawing::Size(650, 22);
            lblWarn->ForeColor = Color::Firebrick;
            gbGrade->Controls->Add(lblWarn);

            // ----- กลุ่ม 3: ประวัติ -----
            GroupBox^ gbHistory = gcnew GroupBox();
            gbHistory->Text = L"ประวัติการวัด (กด \"บันทึกลงประวัติ\" ในฟอร์มผลการวิเคราะห์)";
            gbHistory->Location = Point(12, 336);
            gbHistory->Size = System::Drawing::Size(676, 304);

            grid = gcnew DataGridView();
            grid->Location = Point(10, 26);
            grid->Size = System::Drawing::Size(656, 232);
            grid->ReadOnly = true;
            grid->AllowUserToAddRows = false;
            grid->AllowUserToDeleteRows = false;
            grid->RowHeadersVisible = false;
            grid->SelectionMode = DataGridViewSelectionMode::FullRowSelect;
            grid->AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::Fill;
            cli::array<String^>^ cols = gcnew cli::array<String^> {
                L"ชื่อ", L"เวลา", L"ไขมัน %", L"เกรด", L"เกล็ด", L"ขนาดเฉลี่ย %", L"ละเอียด %", L"สม่ำเสมอ %"
            };
            for (int i = 0; i < cols->Length; ++i) grid->Columns->Add(String::Format(L"c{0}", i), cols[i]);

            Button^ btnSave = gcnew Button();
            btnSave->Text = L"บันทึกเป็นไฟล์ CSV";
            btnSave->Location = Point(10, 264);
            btnSave->Size = System::Drawing::Size(160, 32);
            btnSave->Click += gcnew EventHandler(this, &SettingsForm::btnSave_Click);

            Button^ btnClear = gcnew Button();
            btnClear->Text = L"ล้างประวัติ";
            btnClear->Location = Point(180, 264);
            btnClear->Size = System::Drawing::Size(120, 32);
            btnClear->Click += gcnew EventHandler(this, &SettingsForm::btnClear_Click);

            gbHistory->Controls->Add(grid);
            gbHistory->Controls->Add(btnSave);
            gbHistory->Controls->Add(btnClear);

            this->Controls->Add(gbSeg);
            this->Controls->Add(gbGrade);
            this->Controls->Add(gbHistory);
            this->FormClosing += gcnew FormClosingEventHandler(this, &SettingsForm::OnFormClosing);
        }

        // นำค่าจาก settings มาแสดงบนหน้าจอ
        void LoadFromSettings() {
            const marbling::Settings& s = *state->settings;
            bars[0]->Value = Clamp(s.sensitivity, bars[0]);
            bars[1]->Value = Clamp(s.glareV, bars[1]);
            bars[2]->Value = Clamp(s.glareS, bars[2]);
            bars[3]->Value = Clamp((s.kernelSize - 1) / 2, bars[3]);
            bars[4]->Value = Clamp(s.minFleckArea, bars[4]);
            for (int i = 0; i < 4; ++i) limits[i]->Value = Decimal(s.gradeLimits[i]);
            UpdateValueLabels();
        }

        static int Clamp(int v, TrackBar^ bar) {
            return Math::Max(bar->Minimum, Math::Min(bar->Maximum, v));
        }

        void UpdateValueLabels() {
            valueLabels[0]->Text = bars[0]->Value.ToString();
            valueLabels[1]->Text = bars[1]->Value.ToString();
            valueLabels[2]->Text = bars[2]->Value.ToString();
            int k = bars[3]->Value * 2 + 1;
            valueLabels[3]->Text = k == 1 ? L"ปิด" : String::Format(L"{0}x{0}", k);
            valueLabels[4]->Text = bars[4]->Value.ToString();
        }

        void OnBarChanged(Object^ sender, EventArgs^ e) {
            UpdateValueLabels();
            if (loading) return;
            marbling::Settings& s = *state->settings;
            s.sensitivity = bars[0]->Value;
            s.glareV = bars[1]->Value;
            s.glareS = bars[2]->Value;
            s.kernelSize = bars[3]->Value * 2 + 1;
            s.minFleckArea = bars[4]->Value;
            state->RaiseSettingsChanged();
        }

        void OnLimitChanged(Object^ sender, EventArgs^ e) {
            if (loading) return;
            double v[4];
            for (int i = 0; i < 4; ++i) v[i] = Decimal::ToDouble(limits[i]->Value);
            if (!(v[0] < v[1] && v[1] < v[2] && v[2] < v[3])) {
                lblWarn->Text = L"ค่าต้องเรียงจากน้อยไปมาก ยังไม่ได้นำค่าชุดนี้ไปใช้";
                return;
            }
            lblWarn->Text = L"";
            for (int i = 0; i < 4; ++i) state->settings->gradeLimits[i] = v[i];
            state->RaiseSettingsChanged();
        }

        void btnDefault_Click(Object^ sender, EventArgs^ e) {
            marbling::Analyzer::resetSettings(*state->settings);
            loading = true;
            LoadFromSettings();
            loading = false;
            lblWarn->Text = L"";
            state->RaiseSettingsChanged();
        }

        void OnHistoryChanged(Object^ sender, EventArgs^ e) { RefreshHistory(); }

        void RefreshHistory() {
            grid->Rows->Clear();
            for each (HistoryEntry^ h in state->History) {
                grid->Rows->Add(gcnew cli::array<Object^> {
                    h->Name, h->Time.ToString(L"HH:mm:ss"),
                    h->FatPercent.ToString(L"F2"), h->Grade.ToString(), h->FleckCount.ToString(),
                    h->MeanFleckPercent.ToString(L"F3"), h->FineIndex.ToString(L"F1"),
                    h->Uniformity.ToString(L"F1")
                });
            }
        }

        void btnSave_Click(Object^ sender, EventArgs^ e) {
            if (state->History->Count == 0) {
                MessageBox::Show(this, L"ยังไม่มีรายการในประวัติ", L"บันทึกไฟล์",
                                 MessageBoxButtons::OK, MessageBoxIcon::Information);
                return;
            }
            SaveFileDialog^ dlg = gcnew SaveFileDialog();
            dlg->Filter = L"CSV (*.csv)|*.csv";
            dlg->FileName = String::Format(L"marbling_{0}.csv", DateTime::Now.ToString(L"yyyyMMdd_HHmm"));
            if (dlg->ShowDialog(this) != System::Windows::Forms::DialogResult::OK) return;

            Globalization::CultureInfo^ inv = Globalization::CultureInfo::InvariantCulture;
            IO::StreamWriter^ w = nullptr;
            try {
                // UTF-8 แบบมี BOM เพื่อให้ Excel อ่านภาษาไทยได้
                w = gcnew IO::StreamWriter(dlg->FileName, false, gcnew System::Text::UTF8Encoding(true));
                w->WriteLine(L"ชื่อ,วันเวลา,ไขมันแทรก(%),เกรด,จำนวนเกล็ด,ขนาดเกล็ดเฉลี่ย(%),ความละเอียด(%),ความสม่ำเสมอ(%),แสงสะท้อน(%)");
                for each (HistoryEntry^ h in state->History) {
                    w->WriteLine(String::Format(inv, L"\"{0}\",{1},{2:F2},{3},{4},{5:F3},{6:F1},{7:F1},{8:F2}",
                        h->Name->Replace(L"\"", L"\"\""), h->Time.ToString(L"yyyy-MM-dd HH:mm:ss", inv),
                        h->FatPercent, h->Grade, h->FleckCount, h->MeanFleckPercent,
                        h->FineIndex, h->Uniformity, h->GlarePercent));
                }
                w->Close();
                MessageBox::Show(this, L"บันทึกแล้ว: " + dlg->FileName, L"บันทึกไฟล์",
                                 MessageBoxButtons::OK, MessageBoxIcon::Information);
            }
            catch (Exception^ ex) {
                if (w != nullptr) w->Close();
                MessageBox::Show(this, L"บันทึกไม่สำเร็จ: " + ex->Message, L"บันทึกไฟล์",
                                 MessageBoxButtons::OK, MessageBoxIcon::Error);
            }
        }

        void btnClear_Click(Object^ sender, EventArgs^ e) {
            if (state->History->Count == 0) return;
            if (MessageBox::Show(this, L"ล้างประวัติทั้งหมดหรือไม่", L"ล้างประวัติ",
                                 MessageBoxButtons::YesNo, MessageBoxIcon::Question)
                != System::Windows::Forms::DialogResult::Yes) return;
            state->History->Clear();
            state->RaiseHistoryChanged();
        }

        void OnFormClosing(Object^ sender, FormClosingEventArgs^ e) {
            if (e->CloseReason == System::Windows::Forms::CloseReason::UserClosing) {
                e->Cancel = true;
                this->Hide();
            }
        }
    };
}
