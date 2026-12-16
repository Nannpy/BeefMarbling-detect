// รันส่วนประมวลผลกับชุดภาพจริงทั้งชุด แล้วบันทึกค่าที่วัดได้คู่กับเกรดจริง
// อินพุต: ไฟล์รายการ (สร้างจากไฟล์ป้ายกำกับ COCO) แต่ละบรรทัดคือ
//         path,x,y,w,h,grade   โดย x,y,w,h คือกรอบก้อนเนื้อที่ผู้ทำชุดข้อมูลกำหนดไว้
// เอาต์พุต: ไฟล์ CSV หนึ่งบรรทัดต่อหนึ่งภาพ และภาพผลลัพธ์บางส่วน
//
// ใช้กรอบจากชุดข้อมูลแทนการลากเมาส์ และใช้โหมดแยกสีอัตโนมัติ (ไม่มีการคลิกเก็บสี)

#include "../MarblingAnalyzer.h"
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace marbling;

int main(int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: dataset_eval <list.csv> <out.csv> [overlay_dir] [overlay_every_n]\n");
        return 2;
    }
    std::ifstream in(argv[1]);
    std::ofstream out(argv[2]);
    std::string overlayDir = argc > 3 ? argv[3] : "";
    int every = argc > 4 ? std::atoi(argv[4]) : 20;
    if (!in || !out) { std::printf("cannot open list or output\n"); return 2; }

    // [expand_percent] : ขยายกรอบออกทุกด้านเพื่อจำลองการลากกรอบหลวม และเพิ่มคอลัมน์สัดส่วนก้อนเนื้อต่อกรอบ
    bool extra = argc > 9;
    double expand = extra ? std::atof(argv[9]) / 100.0 : 0.0;
    out << "file,true_grade,status,fat_percent,program_grade,flecks,mean_fleck_percent,fine_index,uniformity,glare_percent"
        << (extra ? ",region_ratio" : "") << "\n";
    Settings settings;
    // ตัวเลือกสำหรับทดลองค่าตั้ง: [kernel] [min_fleck] [min_separation]
    if (argc > 5) settings.kernelSize = std::atoi(argv[5]);
    if (argc > 6) settings.minFleckArea = std::atoi(argv[6]);
    if (argc > 7) settings.minSeparation = std::atof(argv[7]);
    bool clickMode = argc > 8 && std::string(argv[8]) == "click";
    ColorSample none;
    std::string line;
    int total = 0, ok = 0;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string path, sx, sy, sw, sh, grade;
        std::getline(ss, path, ','); std::getline(ss, sx, ','); std::getline(ss, sy, ',');
        std::getline(ss, sw, ','); std::getline(ss, sh, ','); std::getline(ss, grade, ',');
        cv::Mat img = cv::imread(path, cv::IMREAD_COLOR);
        ++total;
        if (img.empty()) { out << path << "," << grade << ",-1,,,,,,,\n"; continue; }
        cv::Rect roi((int)std::stod(sx), (int)std::stod(sy), (int)std::stod(sw), (int)std::stod(sh));
        if (expand > 0) {
            int dx = (int)(roi.width * expand), dy = (int)(roi.height * expand);
            roi = cv::Rect(roi.x - dx, roi.y - dy, roi.width + 2 * dx, roi.height + 2 * dy)
                  & cv::Rect(0, 0, img.cols, img.rows);
        }
        ColorSample meat = none, fat = none;
        if (clickMode) {
            // จำลองการคลิก: สีเนื้อ = จุดที่แดงที่สุดในกรอบ, สีไขมัน = จุดที่สว่างที่สุดในกรอบ
            cv::Rect rc = roi & cv::Rect(0, 0, img.cols, img.rows);
            cv::Mat lab, blur;
            cv::GaussianBlur(img(rc), blur, cv::Size(9, 9), 0);
            cv::cvtColor(blur, lab, cv::COLOR_BGR2Lab);
            std::vector<cv::Mat> ch;
            cv::split(lab, ch);
            cv::Point pMeat, pFat;
            cv::minMaxLoc(ch[1], nullptr, nullptr, nullptr, &pMeat);
            cv::minMaxLoc(ch[0], nullptr, nullptr, nullptr, &pFat);
            meat.lab = Analyzer::sampleLab(img, pMeat + rc.tl()); meat.valid = true;
            fat.lab = Analyzer::sampleLab(img, pFat + rc.tl()); fat.valid = true;
        }
        Result r = Analyzer::analyze(img, roi, settings, meat, fat);
        std::string name = path.substr(path.find_last_of("/\\") + 1);
        out << name << "," << grade << "," << r.status << "," << r.fatPercent << "," << r.grade << ","
            << r.fleckCount << "," << r.meanFleckPercent << "," << r.fineIndex << ","
            << r.uniformity << "," << r.glarePercent;
        if (extra) out << "," << (roi.area() > 0 ? r.regionArea / (double)roi.area() : 0.0);
        out << "\n";
        if (r.status == STATUS_OK) {
            ++ok;
            if (!overlayDir.empty() && every > 0 && ok % every == 1) {
                char buf[64];
                std::snprintf(buf, sizeof(buf), "/g%s_%03d.jpg", grade.c_str(), ok);
                cv::imwrite(overlayDir + buf, r.overlayFull);
            }
        }
    }
    std::printf("images=%d analyzed_ok=%d\n", total, ok);
    return 0;
}
