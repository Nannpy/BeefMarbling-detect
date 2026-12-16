#pragma once
// ResultForm (ฟอร์ม 2): แสดงผลการวิเคราะห์ เกรด กราฟขนาดเกล็ดไขมัน
// และภาพแต่ละขั้นของการประมวลผล

#include "CvUtil.h"
#include "AppState.h"

namespace MarblingApp {

    using namespace System;
    using namespace System::Drawing;
    using namespace System::Windows::Forms;

    public ref class ResultForm : public Form {
    public:
        ResultForm(AppState^ appState) {
            state = appState;
            InitializeComponent();
            state->ResultChanged += gcnew EventHandler(this, &ResultForm::OnResultChanged);
            txtName->Text = state->CurrentName;
            RefreshView();
        }

    private:
        AppState^ state;
        Label^ lblGrade;
        Label^ lblGradeText;
        ListView^ lvValues;
        TextBox^ txtName;
        Button^ btnAdd;
        Panel^ panelChart;
        ComboBox^ cmbStage;
        PictureBox^ picStage;

        void InitializeComponent() {
            this->Text = L"ฟอร์ม 2: ผลการวิเคราะห์";
            this->ClientSize = System::Drawing::Size(840, 650);
            this->Font = gcnew System::Drawing::Font(L"Leelawadee UI", 9.75f);
            this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::None;
            this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedSingle;
            this->MaximizeBox = false;
            this->StartPosition = FormStartPosition::Manual;
            this->Location = Point(60, 60);

            Label^ title = gcnew Label();
            title->Text = L"ระดับไขมันแทรก";
            title->Location = Point(12, 10);
            title->AutoSize = true;

            lblGrade = gcnew Label();
            lblGrade->Location = Point(12, 32);
            lblGrade->Size = System::Drawing::Size(110, 84);
            lblGrade->Font = gcnew System::Drawing::Font(L"Segoe UI", 44.0f, FontStyle::Bold);
            lblGrade->TextAlign = ContentAlignment::MiddleCenter;
            lblGrade->BorderStyle = BorderStyle::FixedSingle;

            lblGradeText = gcnew Label();
            lblGradeText->Location = Point(132, 50);
            lblGradeText->Size = System::Drawing::Size(170, 50);
            lblGradeText->Font = gcnew System::Drawing::Font(L"Leelawadee UI", 16.0f, FontStyle::Bold);
            lblGradeText->TextAlign = ContentAlignment::MiddleLeft;

            lvValues = gcnew ListView();
            lvValues->Location = Point(12, 126);
            lvValues->Size = System::Drawing::Size(290, 200);
            lvValues->View = System::Windows::Forms::View::Details;
            lvValues->FullRowSelect = true;
            lvValues->GridLines = true;
            lvValues->HeaderStyle = ColumnHeaderStyle::Nonclickable;
            lvValues->Columns->Add(L"ค่าที่วัด", 165);
            lvValues->Columns->Add(L"ผล", 115);

            Label^ nameLabel = gcnew Label();
            nameLabel->Text = L"ชื่อตัวอย่าง";
            nameLabel->Location = Point(12, 336);
            nameLabel->AutoSize = true;

            txtName = gcnew TextBox();
            txtName->Location = Point(12, 358);
            txtName->Size = System::Drawing::Size(170, 25);

            btnAdd = gcnew Button();
            btnAdd->Text = L"บันทึกลงประวัติ";
            btnAdd->Location = Point(190, 355);
            btnAdd->Size = System::Drawing::Size(112, 30);
            btnAdd->Click += gcnew EventHandler(this, &ResultForm::btnAdd_Click);

            panelChart = gcnew Panel();
            panelChart->Location = Point(12, 398);
            panelChart->Size = System::Drawing::Size(290, 240);
            panelChart->BackColor = Color::White;
            panelChart->BorderStyle = BorderStyle::FixedSingle;
            panelChart->Paint += gcnew PaintEventHandler(this, &ResultForm::panelChart_Paint);

            cmbStage = gcnew ComboBox();
            cmbStage->Location = Point(316, 10);
            cmbStage->Size = System::Drawing::Size(512, 26);
            cmbStage->DropDownStyle = ComboBoxStyle::DropDownList;
            cmbStage->Items->AddRange(gcnew cli::array<Object^> {
                L"ขั้น 1: ภาพในกรอบที่เลือก",
                L"ขั้น 2: ช่องสี a* ของ Lab (ยิ่งสว่างยิ่งแดง)",
                L"ขั้น 3: บริเวณเนื้อแดง",
                L"ขั้น 4: ขอบเขตก้อนเนื้อ (เติมเต็มรู)",
                L"ขั้น 5: ไขมันก่อนลบจุดรบกวน",
                L"ขั้น 6: ไขมันหลังลบจุดรบกวน",
                L"ขั้น 7: ผลลัพธ์ระบายสีทับ"
            });
            cmbStage->SelectedIndex = marbling::kStageCount - 1;
            cmbStage->SelectedIndexChanged += gcnew EventHandler(this, &ResultForm::cmbStage_Changed);

            picStage = gcnew PictureBox();
            picStage->Location = Point(316, 44);
            picStage->Size = System::Drawing::Size(512, 594);
            picStage->SizeMode = PictureBoxSizeMode::Zoom;
            picStage->BackColor = Color::FromArgb(30, 30, 30);
            picStage->BorderStyle = BorderStyle::FixedSingle;

            this->Controls->Add(title);
            this->Controls->Add(lblGrade);
            this->Controls->Add(lblGradeText);
            this->Controls->Add(lvValues);
            this->Controls->Add(nameLabel);
            this->Controls->Add(txtName);
            this->Controls->Add(btnAdd);
            this->Controls->Add(panelChart);
            this->Controls->Add(cmbStage);
            this->Controls->Add(picStage);
            this->FormClosing += gcnew FormClosingEventHandler(this, &ResultForm::OnFormClosing);
        }

        void AddRow(String^ name, String^ value) {
            ListViewItem^ item = gcnew ListViewItem(name);
            item->SubItems->Add(value);
            lvValues->Items->Add(item);
        }

        void OnResultChanged(Object^ sender, EventArgs^ e) {
            txtName->Text = state->CurrentName;
            RefreshView();
        }

        void RefreshView() {
            const marbling::Result& r = *state->result;
            lvValues->Items->Clear();
            bool ok = r.status == marbling::STATUS_OK;
            btnAdd->Enabled = ok;
            if (!ok) {
                lblGrade->Text = L"-";
                lblGrade->BackColor = SystemColors::Control;
                lblGradeText->Text = L"ยังไม่มีผล";
                AddRow(L"สถานะ", r.status == marbling::STATUS_NO_MEAT ? L"ไม่พบเนื้อแดง" : L"รอการเลือกกรอบ");
            } else {
                lblGrade->Text = r.grade.ToString();
                lblGrade->BackColor = GradeColor(r.grade);
                lblGradeText->Text = AppState::GradeText(r.grade);
                AddRow(L"ไขมันแทรก", String::Format(L"{0:F2} %", r.fatPercent));
                AddRow(L"จำนวนเกล็ดไขมัน", String::Format(L"{0} ชิ้น", r.fleckCount));
                AddRow(L"ขนาดเกล็ดเฉลี่ย", String::Format(L"{0:F3} %", r.meanFleckPercent));
                AddRow(L"ความละเอียดของลาย", String::Format(L"{0:F1} %", r.fineIndex));
                AddRow(L"ความสม่ำเสมอ", String::Format(L"{0:F1} %", r.uniformity));
                AddRow(L"แสงสะท้อนที่ตัดออก", String::Format(L"{0:F2} %", r.glarePercent));
                AddRow(L"วิธีแยกสี", r.usedSamples ? L"สีที่คลิก" : L"อัตโนมัติ (Otsu)");
            }
            ShowStage();
            panelChart->Invalidate();
        }

        static Color GradeColor(int grade) {
            switch (grade) {
            case 1: return Color::FromArgb(220, 220, 220);
            case 2: return Color::FromArgb(255, 236, 179);
            case 3: return Color::FromArgb(255, 213, 79);
            case 4: return Color::FromArgb(255, 167, 38);
            default: return Color::FromArgb(239, 83, 80);
            }
        }

        void ShowStage() {
            const marbling::Result& r = *state->result;
            int i = cmbStage->SelectedIndex;
            if (i < 0 || i >= marbling::kStageCount || r.stages[i].empty()) {
                CvUtil::SetImage(picStage, nullptr);
                return;
            }
            CvUtil::SetImage(picStage, CvUtil::MatToBitmap(r.stages[i]));
        }

        void cmbStage_Changed(Object^ sender, EventArgs^ e) { ShowStage(); }

        // กราฟแท่ง: จำนวนเกล็ดไขมันในแต่ละช่วงขนาด
        void panelChart_Paint(Object^ sender, PaintEventArgs^ e) {
            Graphics^ g = e->Graphics;
            System::Drawing::Font^ small = gcnew System::Drawing::Font(L"Leelawadee UI", 8.0f);
            g->DrawString(L"จำนวนเกล็ดไขมันตามขนาด", this->Font, Brushes::Black, 6, 4);
            g->DrawString(L"(ขนาดเป็น % ของพื้นที่ก้อนเนื้อ)", small, Brushes::DimGray, 6, 24);

            const marbling::Result& r = *state->result;
            cli::array<String^>^ names = gcnew cli::array<String^> {
                L"<0.01", L"0.01-0.05", L"0.05-0.2", L"0.2-1", L">=1"
            };
            int maxCount = 1;
            for (int i = 0; i < marbling::kHistogramBins; ++i)
                maxCount = Math::Max(maxCount, r.histogram[i]);

            int left = 10, bottom = panelChart->ClientSize.Height - 26, top = 62;
            int slot = (panelChart->ClientSize.Width - 2 * left) / marbling::kHistogramBins;
            StringFormat^ center = gcnew StringFormat();
            center->Alignment = StringAlignment::Center;
            g->DrawLine(Pens::Gray, left, bottom, left + slot * marbling::kHistogramBins, bottom);
            for (int i = 0; i < marbling::kHistogramBins; ++i) {
                int count = r.status == marbling::STATUS_OK ? r.histogram[i] : 0;
                int h = (bottom - top) * count / maxCount;
                System::Drawing::Rectangle bar(left + i * slot + 6, bottom - h, slot - 12, h);
                g->FillRectangle(Brushes::SteelBlue, bar);
                RectangleF labelBox((float)(left + i * slot), (float)(bottom + 4), (float)slot, 18.0f);
                g->DrawString(names[i], small, Brushes::Black, labelBox, center);
                RectangleF countBox((float)(left + i * slot), (float)(bottom - h - 18), (float)slot, 16.0f);
                g->DrawString(count.ToString(), small, Brushes::Black, countBox, center);
            }
            delete small;
            delete center;
        }

        void btnAdd_Click(Object^ sender, EventArgs^ e) {
            const marbling::Result& r = *state->result;
            if (r.status != marbling::STATUS_OK) return;
            HistoryEntry^ entry = gcnew HistoryEntry();
            String^ name = txtName->Text->Trim();
            entry->Name = name->Length > 0 ? name : String::Format(L"ตัวอย่าง {0}", state->History->Count + 1);
            entry->Time = DateTime::Now;
            entry->FatPercent = r.fatPercent;
            entry->Grade = r.grade;
            entry->FleckCount = r.fleckCount;
            entry->MeanFleckPercent = r.meanFleckPercent;
            entry->FineIndex = r.fineIndex;
            entry->Uniformity = r.uniformity;
            entry->GlarePercent = r.glarePercent;
            state->History->Add(entry);
            state->RaiseHistoryChanged();
            this->Text = String::Format(L"ฟอร์ม 2: ผลการวิเคราะห์ (บันทึกแล้ว {0} รายการ)", state->History->Count);
        }

        // กดปิดหน้าต่าง = ซ่อนไว้ เปิดใหม่ได้จากฟอร์มหลัก
        void OnFormClosing(Object^ sender, FormClosingEventArgs^ e) {
            if (e->CloseReason == System::Windows::Forms::CloseReason::UserClosing) {
                e->Cancel = true;
                this->Hide();
            }
        }
    };
}
