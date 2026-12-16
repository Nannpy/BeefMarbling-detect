#include "MarblingAnalyzer.h"

#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <cmath>

namespace marbling {

const double kHistogramEdges[kHistogramBins - 1] = { 0.01, 0.05, 0.2, 1.0 };

static int makeOdd(int v) { return (v % 2 == 0) ? v + 1 : v; }

void Analyzer::resetSettings(Settings& settings) { settings = Settings(); }

void Analyzer::clearResult(Result& result) { result = Result(); }

int Analyzer::gradeFor(double fatPercent, const Settings& s) {
    int grade = 1;
    for (int i = 0; i < 4; ++i)
        if (fatPercent >= s.gradeLimits[i]) grade = i + 2;
    return grade;
}

cv::Vec3f Analyzer::sampleLab(const cv::Mat& bgr, cv::Point p, int radius, cv::Vec3b* meanBgr) {
    cv::Rect patch(p.x - radius, p.y - radius, 2 * radius + 1, 2 * radius + 1);
    patch &= cv::Rect(0, 0, bgr.cols, bgr.rows);
    if (patch.area() == 0) return cv::Vec3f(0, 0, 0);

    cv::Mat lab;
    cv::cvtColor(bgr(patch), lab, cv::COLOR_BGR2Lab);
    cv::Scalar mLab = cv::mean(lab);
    if (meanBgr) {
        cv::Scalar mBgr = cv::mean(bgr(patch));
        *meanBgr = cv::Vec3b((uchar)mBgr[0], (uchar)mBgr[1], (uchar)mBgr[2]);
    }
    return cv::Vec3f((float)mLab[0], (float)mLab[1], (float)mLab[2]);
}

// ระยะห่างสี (ยกกำลังสอง) ของทุกพิกเซลจากสีตัวอย่าง
static cv::Mat squaredDistance(const cv::Mat& lab32, const cv::Vec3f& ref) {
    cv::Mat diff = lab32 - cv::Scalar(ref[0], ref[1], ref[2]);
    cv::Mat sq = diff.mul(diff);
    std::vector<cv::Mat> ch;
    cv::split(sq, ch);
    return ch[0] + ch[1] + ch[2];
}

Result Analyzer::analyze(const cv::Mat& bgr, cv::Rect roi, const Settings& settings,
                         const ColorSample& meat, const ColorSample& fat) {
    Result r;
    if (bgr.empty() || bgr.channels() != 3) { r.status = STATUS_ROI_TOO_SMALL; return r; }

    roi &= cv::Rect(0, 0, bgr.cols, bgr.rows);
    r.roi = roi;
    if (roi.width < 20 || roi.height < 20) { r.status = STATUS_ROI_TOO_SMALL; return r; }

    // ขั้น 1: ตัดภาพตามกรอบ แล้วเบลอเล็กน้อยเพื่อลดจุดรบกวน
    cv::Mat crop = bgr(roi).clone();
    cv::Mat smooth;
    cv::GaussianBlur(crop, smooth, cv::Size(3, 3), 0);

    // ขั้น 2: แปลงสี Lab (แยกแดง/ขาว) และ HSV (หาแสงสะท้อน)
    cv::Mat lab8, hsv;
    cv::cvtColor(smooth, lab8, cv::COLOR_BGR2Lab);
    cv::cvtColor(smooth, hsv, cv::COLOR_BGR2HSV);
    std::vector<cv::Mat> labCh;
    cv::split(lab8, labCh);
    const cv::Mat& chL = labCh[0];
    const cv::Mat& chA = labCh[1];   // a* : ยิ่งมากยิ่งแดง (128 = กลาง)

    // ขั้น 3: หาพิกเซลเนื้อแดง
    cv::Mat lean;
    r.usedSamples = meat.valid && fat.valid;
    if (r.usedSamples) {
        // ใกล้สีเนื้อแดงที่คลิกมากกว่าสีไขมันที่คลิก และต้องมีความแดงพอ
        cv::Mat lab32;
        lab8.convertTo(lab32, CV_32F);
        cv::Mat dMeat = squaredDistance(lab32, meat.lab);
        cv::Mat dFat = squaredDistance(lab32, fat.lab);
        double f = 0.5 + settings.sensitivity / 100.0;   // 0.5 .. 1.5
        cv::Mat closer = (dMeat * (f * f)) < dFat;
        double aMin = 128.0 + 0.4 * (meat.lab[1] - 128.0);
        cv::Mat redEnough = chA > aMin;
        lean = closer & redEnough;
    } else {
        // ไม่มีสีตัวอย่าง: ใช้ Otsu บนช่อง a* หาเส้นแบ่งแดง/ไม่แดงเอง
        cv::Mat tmp;
        double t = cv::threshold(chA, tmp, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
        t += (settings.sensitivity - 50) * 0.2;
        // เนื้อแดงต้องแดงจริง: กันกรณีในกรอบไม่มีเนื้อเลยแล้ว Otsu ไปแบ่งสัญญาณรบกวน
        t = std::max(t, 136.0);
        lean = chA > t;
    }

    // ขั้น 4: หาขอบเขตก้อนเนื้อ = ปิดรูในเนื้อแดง แล้วเติมเต็มก้อนที่ใหญ่ที่สุด
    // ไขมันแทรกที่อยู่ข้างในจะถูกรวมเข้ามา ส่วนพื้นหลังและไขมันขอบนอกจะถูกตัดออก
    int closeK = makeOdd(std::max(9, std::min(roi.width, roi.height) / 25));
    cv::Mat closed;
    cv::morphologyEx(lean, closed, cv::MORPH_CLOSE,
                     cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(closeK, closeK)));
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(closed, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    int best = -1;
    double bestArea = 0;
    for (int i = 0; i < (int)contours.size(); ++i) {
        double a = cv::contourArea(contours[i]);
        if (a > bestArea) { bestArea = a; best = i; }
    }
    cv::Mat region = cv::Mat::zeros(crop.size(), CV_8UC1);
    if (best >= 0) cv::drawContours(region, contours, best, cv::Scalar(255), cv::FILLED);

    cv::Mat aView;
    cv::normalize(chA, aView, 0, 255, cv::NORM_MINMAX);
    r.stages[0] = crop;
    r.stages[1] = aView;
    r.stages[2] = lean.clone();
    r.stages[3] = region.clone();

    if (best < 0 || bestArea < 0.05 * roi.area()) { r.status = STATUS_NO_MEAT; return r; }

    // ขั้น 4.5 (ทั้งสองโหมด): หาเส้นแบ่งแดง/ไม่แดงใหม่ โดยดูเฉพาะพิกเซลในก้อนเนื้อ
    // รอบแรกคิดรวมพื้นหลังและไขมันขอบนอก จึงมองไม่เห็นลายไขมันบาง ๆ สีชมพู
    // ในโหมดคลิกสี สีที่คลิกใช้หาก้อนเนื้อ ส่วนลายไขมันข้างในใช้เส้นแบ่งนี้เหมือนโหมดอัตโนมัติ
    // เพื่อให้สองโหมดให้เปอร์เซ็นต์ในระดับเดียวกันและใช้เกณฑ์เกรดชุดเดียวกันได้
    {
        std::vector<uchar> inside;
        inside.reserve((size_t)bestArea);
        for (int y = 0; y < chA.rows; ++y) {
            const uchar* ap = chA.ptr<uchar>(y);
            const uchar* rp = region.ptr<uchar>(y);
            for (int x = 0; x < chA.cols; ++x) if (rp[x]) inside.push_back(ap[x]);
        }
        if (inside.size() > 100) {
            cv::Mat values(inside), tmp;
            double t2 = cv::threshold(values, tmp, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
            double sumLo = 0, sumHi = 0; size_t nLo = 0, nHi = 0;
            for (uchar v : inside) { if (v > t2) { sumHi += v; ++nHi; } else { sumLo += v; ++nLo; } }
            // ใช้เส้นแบ่งใหม่เฉพาะเมื่อสองกลุ่มต่างกันชัด (กันกรณีเนื้อแทบไม่มีไขมัน)
            if (nLo > 0 && nHi > 0 && (sumHi / nHi - sumLo / nLo) >= settings.minSeparation) {
                t2 += (settings.sensitivity - 50) * 0.2;
                lean = chA > t2;
                r.stages[2] = lean.clone();
            }
        }
    }

    // ขั้น 5: ตัดแสงสะท้อน (สว่างจัดและแทบไม่มีสี) ออกจากการนับ
    cv::Mat glare;
    cv::inRange(hsv, cv::Scalar(0, 0, settings.glareV), cv::Scalar(180, settings.glareS, 255), glare);
    glare &= region;

    // ขั้น 6: ไขมัน = อยู่ในก้อนเนื้อ ไม่ใช่เนื้อแดง ไม่ใช่แสงสะท้อน และสว่างกว่าเนื้อแดงเฉลี่ย
    cv::Mat leanIn = lean & region;
    double meanLeanL = cv::mean(chL, leanIn)[0];
    cv::Mat fatRaw = region & ~lean & ~glare & (chL > meanLeanL);
    r.stages[4] = fatRaw.clone();

    // ขั้น 7: ลบจุดรบกวนด้วย morphology และตัดเกล็ดที่เล็กเกินไป
    cv::Mat fatMask = fatRaw.clone();
    int k = std::max(1, settings.kernelSize);
    if (k > 1) {
        k = makeOdd(k);
        cv::morphologyEx(fatMask, fatMask, cv::MORPH_OPEN,
                         cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(k, k)));
    }
    cv::Mat labels, stats, centroids;
    int n = cv::connectedComponentsWithStats(fatMask, labels, stats, centroids, 8, CV_32S);

    double validArea = (double)cv::countNonZero(region & ~glare);
    if (validArea < 1) { r.status = STATUS_NO_MEAT; return r; }

    std::vector<uchar> keep(n, 0);
    std::vector<double> areas;
    for (int i = 1; i < n; ++i) {
        int a = stats.at<int>(i, cv::CC_STAT_AREA);
        if (a >= settings.minFleckArea) { keep[i] = 1; areas.push_back((double)a); }
    }
    for (int y = 0; y < fatMask.rows; ++y) {
        const int* lp = labels.ptr<int>(y);
        uchar* mp = fatMask.ptr<uchar>(y);
        for (int x = 0; x < fatMask.cols; ++x) mp[x] = keep[lp[x]] ? 255 : 0;
    }
    r.stages[5] = fatMask.clone();

    // ขั้น 8: คำนวณค่าที่วัด
    double fatArea = 0, fineArea = 0;
    for (double a : areas) {
        fatArea += a;
        double pct = a / validArea * 100.0;
        if (pct < 0.2) fineArea += a;
        int bin = 0;
        while (bin < kHistogramBins - 1 && pct >= kHistogramEdges[bin]) ++bin;
        r.histogram[bin]++;
    }
    r.regionArea = validArea;
    r.fatArea = fatArea;
    r.fatPercent = fatArea / validArea * 100.0;
    r.fleckCount = (int)areas.size();
    r.meanFleckPercent = areas.empty() ? 0 : (fatArea / areas.size()) / validArea * 100.0;
    r.fineIndex = fatArea > 0 ? fineArea / fatArea * 100.0 : 0;
    r.glarePercent = cv::countNonZero(glare) / (double)cv::countNonZero(region) * 100.0;

    // ความสม่ำเสมอ: แบ่งก้อนเนื้อเป็นตาราง 3x3 แล้วดูว่า % ไขมันแต่ละช่องต่างกันแค่ไหน
    cv::Rect box = cv::boundingRect(contours[best]) & cv::Rect(0, 0, crop.cols, crop.rows);
    std::vector<double> cellPct;
    cv::Mat validMask = region & ~glare;
    for (int gy = 0; gy < 3; ++gy) {
        for (int gx = 0; gx < 3; ++gx) {
            cv::Rect cell(box.x + gx * box.width / 3, box.y + gy * box.height / 3,
                          box.width / 3, box.height / 3);
            if (cell.area() == 0) continue;
            double v = cv::countNonZero(validMask(cell));
            if (v < 0.25 * cell.area()) continue;      // ช่องที่แทบไม่มีเนื้อ ไม่นำมาคิด
            cellPct.push_back(cv::countNonZero(fatMask(cell)) / v * 100.0);
        }
    }
    if (cellPct.size() >= 2) {
        double mean = 0, var = 0;
        for (double v : cellPct) mean += v;
        mean /= cellPct.size();
        for (double v : cellPct) var += (v - mean) * (v - mean);
        double sd = std::sqrt(var / cellPct.size());
        r.uniformity = mean > 0 ? std::max(0.0, 1.0 - sd / mean) * 100.0 : 0;
    }

    r.grade = gradeFor(r.fatPercent, settings);

    // ขั้น 9: ภาพผลลัพธ์ ระบายสีทับไขมัน (เขียว) แสงสะท้อน (น้ำเงิน) และวาดขอบก้อนเนื้อ
    cv::Mat overlayRoi = crop.clone();
    cv::Mat green(crop.size(), CV_8UC3, cv::Scalar(0, 255, 0));
    cv::Mat blue(crop.size(), CV_8UC3, cv::Scalar(255, 80, 0));
    cv::Mat blended;
    cv::addWeighted(crop, 0.35, green, 0.65, 0, blended);
    blended.copyTo(overlayRoi, fatMask);
    cv::addWeighted(crop, 0.35, blue, 0.65, 0, blended);
    blended.copyTo(overlayRoi, glare);
    cv::drawContours(overlayRoi, contours, best, cv::Scalar(255, 255, 255), 2);
    r.stages[6] = overlayRoi;

    r.overlayFull = bgr.clone();
    overlayRoi.copyTo(r.overlayFull(roi));
    int thick = std::max(2, bgr.cols / 400);
    cv::rectangle(r.overlayFull, roi, cv::Scalar(0, 255, 255), thick);

    r.status = STATUS_OK;
    return r;
}

} // namespace marbling
