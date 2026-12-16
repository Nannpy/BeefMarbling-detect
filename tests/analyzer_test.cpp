// ทดสอบส่วนประมวลผลด้วยภาพสังเคราะห์ที่รู้ค่า % ไขมันจริง
// สร้างภาพ "ก้อนเนื้อแดง + จุดไขมันขาว" แล้วเทียบค่าที่โปรแกรมวัดกับค่าจริง
// ภาพที่สร้างจะถูกบันทึกไว้ในโฟลเดอร์ที่ระบุ ใช้เป็นภาพทดสอบในรายงานได้

#include "../MarblingAnalyzer.h"
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <cstdio>
#include <cmath>
#include <string>

using namespace marbling;

struct Synthetic {
    cv::Mat image;
    double truePercent;
    cv::Rect roi;
};

// flecks = จำนวนจุดไขมัน, rMin..rMax = รัศมีจุด, glare = ใส่จุดแสงสะท้อนหรือไม่
static Synthetic makeImage(int flecks, int rMin, int rMax, bool glare, unsigned seed) {
    cv::RNG rng(seed);
    const int W = 640, H = 480;
    cv::Mat img(H, W, CV_8UC3, cv::Scalar(40, 40, 40));          // พื้นหลังเทาเข้ม
    cv::Mat meat = cv::Mat::zeros(H, W, CV_8UC1);
    cv::ellipse(meat, cv::Point(W / 2, H / 2), cv::Size(220, 160), 0, 0, 360, cv::Scalar(255), cv::FILLED);

    // ไขมันขอบนอก (ไม่ควรถูกนับ) วาดเป็นแถบขาวรอบก้อนเนื้อ
    cv::ellipse(img, cv::Point(W / 2, H / 2), cv::Size(240, 180), 0, 0, 360, cv::Scalar(205, 225, 235), cv::FILLED);
    img.setTo(cv::Scalar(45, 40, 165), meat);                    // เนื้อแดง (BGR)

    cv::Mat fat = cv::Mat::zeros(H, W, CV_8UC1);
    for (int i = 0; i < flecks; ++i) {
        // สุ่มตำแหน่งให้อยู่ลึกเข้ามาในก้อนเนื้อ ไม่แตะขอบ
        double ang = rng.uniform(0.0, 2 * CV_PI), rad = std::sqrt(rng.uniform(0.0, 1.0)) * 0.80;
        cv::Point c(W / 2 + (int)(220 * rad * std::cos(ang)), H / 2 + (int)(160 * rad * std::sin(ang)));
        int rr = rng.uniform(rMin, rMax + 1);
        cv::circle(fat, c, rr, cv::Scalar(255), cv::FILLED);
    }
    fat &= meat;
    img.setTo(cv::Scalar(205, 225, 235), fat);                   // ไขมันสีครีม

    cv::Mat glareMask = cv::Mat::zeros(H, W, CV_8UC1);
    if (glare) {
        cv::ellipse(glareMask, cv::Point(W / 2 - 90, H / 2 - 60), cv::Size(30, 12), 20, 0, 360, cv::Scalar(255), cv::FILLED);
        glareMask &= meat;
        img.setTo(cv::Scalar(255, 255, 255), glareMask);         // แสงสะท้อนขาวจัด
    }

    // เพิ่มสัญญาณรบกวนเล็กน้อยให้ใกล้ภาพจริง
    cv::Mat noise(H, W, CV_8UC3);
    rng.fill(noise, cv::RNG::NORMAL, cv::Scalar::all(0), cv::Scalar::all(4));
    cv::Mat img16, noise16;
    img.convertTo(img16, CV_16SC3);
    cv::Mat n16(H, W, CV_16SC3);
    rng.fill(n16, cv::RNG::NORMAL, cv::Scalar::all(0), cv::Scalar::all(4));
    img16 += n16;
    img16.convertTo(img, CV_8UC3);

    Synthetic s;
    s.image = img;
    cv::Mat valid = meat & ~glareMask;
    s.truePercent = cv::countNonZero(fat & valid) / (double)cv::countNonZero(valid) * 100.0;
    s.roi = cv::Rect(30, 20, W - 60, H - 40);
    return s;
}

int main(int argc, char** argv) {
    std::string outDir = argc > 1 ? argv[1] : ".";
    struct Case { const char* name; int flecks, rMin, rMax; bool glare; };
    Case cases[] = {
        { "synthetic_level1",        12, 2, 4, false },
        { "synthetic_level2",       100, 2, 6, false },
        { "synthetic_level3",       190, 2, 6, false },
        { "synthetic_level4",       280, 2, 7, false },
        { "synthetic_level5",       520, 2, 7, false },
        { "synthetic_level3_glare", 190, 2, 6, true  },
    };

    int failures = 0;
    std::printf("%-28s %8s %8s %8s %6s %7s %6s  %s\n", "case", "true%", "auto%", "click%", "grade", "flecks", "glare%", "result");
    unsigned seed = 7;
    for (const Case& c : cases) {
        Synthetic s = makeImage(c.flecks, c.rMin, c.rMax, c.glare, seed++);
        cv::imwrite(outDir + "/" + c.name + ".png", s.image);

        Settings settings;
        ColorSample none;
        Result rAuto = Analyzer::analyze(s.image, s.roi, settings, none, none);

        // จำลองการคลิก: เนื้อแดงที่มุมซ้ายของก้อน และสีไขมันจากค่าที่ใช้วาด
        ColorSample meat, fat;
        cv::Mat ref(1, 2, CV_8UC3);
        ref.at<cv::Vec3b>(0, 0) = cv::Vec3b(45, 40, 165);
        ref.at<cv::Vec3b>(0, 1) = cv::Vec3b(205, 225, 235);
        meat.valid = fat.valid = true;
        meat.lab = Analyzer::sampleLab(ref, cv::Point(0, 0), 0);
        fat.lab = Analyzer::sampleLab(ref, cv::Point(1, 0), 0);
        Result rClick = Analyzer::analyze(s.image, s.roi, settings, meat, fat);

        bool ok = rAuto.status == STATUS_OK && rClick.status == STATUS_OK;
        // ยอมให้คลาดเคลื่อนได้ 1.5 จุดเปอร์เซ็นต์ หรือ 15% ของค่าจริง (อย่างใดมากกว่า)
        double tol = std::max(1.5, 0.15 * s.truePercent);
        ok = ok && std::fabs(rAuto.fatPercent - s.truePercent) <= tol
                && std::fabs(rClick.fatPercent - s.truePercent) <= tol;
        if (c.glare) ok = ok && rAuto.glarePercent > 0.3;
        if (!ok) ++failures;

        std::printf("%-28s %8.2f %8.2f %8.2f %6d %7d %6.2f  %s\n", c.name, s.truePercent,
                    rAuto.fatPercent, rClick.fatPercent, rAuto.grade, rAuto.fleckCount,
                    rAuto.glarePercent, ok ? "PASS" : "FAIL");
        if (rAuto.status == STATUS_OK) cv::imwrite(outDir + "/" + c.name + "_overlay.png", rAuto.overlayFull);
    }

    // กรณีผิดปกติ: กรอบเล็กเกินไป และกรอบที่ไม่มีเนื้อ
    Synthetic s = makeImage(50, 2, 5, false, 99);
    Settings settings;
    ColorSample none;
    Result small = Analyzer::analyze(s.image, cv::Rect(10, 10, 8, 8), settings, none, none);
    cv::Mat blank(480, 640, CV_8UC3, cv::Scalar(40, 40, 40));
    Result empty = Analyzer::analyze(blank, cv::Rect(50, 50, 300, 300), settings, none, none);
    bool edgeOk = small.status == STATUS_ROI_TOO_SMALL && empty.status != STATUS_OK;
    std::printf("edge cases (tiny roi / no meat): %s (status %d, %d)\n", edgeOk ? "PASS" : "FAIL", small.status, empty.status);
    if (!edgeOk) ++failures;

    std::printf("%s\n", failures == 0 ? "ALL PASS" : "SOME FAILED");
    return failures;
}
