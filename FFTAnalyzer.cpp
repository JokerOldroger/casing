#include "pch.h"
#include "FFTAnalyzer.h"
#include <numeric>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <cmath>

CFFTAnalyzer::CFFTAnalyzer() 
{
    InitializeHammingWindow();
    m_windowCorrection = CalculateWindowCorrectionFactor();
}

// 设置频率范围
void CFFTAnalyzer::SetFrequencyBand(int nStartFreq, int nEndFreq)
{
    CSingleLock lock(&m_csData, TRUE);
    const float nyquistFreq = m_fSampleRate / 2.0f;
    if (nStartFreq >= 0 && nEndFreq <= nyquistFreq) {
        m_nStartFreq = nStartFreq;
        m_nEndFreq = nEndFreq;
    }
    // 计算目标频段索引
    m_targetStartIndex = static_cast<int>(nStartFreq * m_nWindowSize / m_fSampleRate);  //57
    m_targetEndIndex = static_cast<int>(nEndFreq * m_nWindowSize / m_fSampleRate);      //64

    // 索引边界保护
    m_targetStartIndex = max(0, min(m_targetStartIndex, m_nWindowSize / 2 - 1));
    m_targetEndIndex = max(0, min(m_targetEndIndex, m_nWindowSize / 2 - 1));
}

// 新增基线频段设置
void CFFTAnalyzer::SetBaselineBand(int startFreq, int endFreq) {
    CSingleLock lock(&m_csData, TRUE);

    m_nStartBaseFreq = startFreq;
    m_nEndBaseFreq = endFreq;

    // 计算基线频段索引（用于动态抑制）
    m_nBaseStartIndex = static_cast<int>(startFreq * m_nWindowSize / m_fSampleRate);
    m_nBaseEndIndex = static_cast<int>(endFreq * m_nWindowSize / m_fSampleRate);

    m_nBaseStartIndex = max(0, min(m_nBaseStartIndex, m_nWindowSize / 2 - 1));
    m_nBaseEndIndex = max(0, min(m_nBaseEndIndex, m_nWindowSize / 2 - 1));
}

void CFFTAnalyzer::SetThreshold(float fVal)
{
    CSingleLock lock(&m_csData, TRUE);
    m_baseThreshold = fVal;// *m_windowCorrection; // 应用窗修正
}

void CFFTAnalyzer::SetWindowParams(int nSize, int nOverlap)
{
    CSingleLock lock(&m_csData, TRUE);

    // 强制窗口大小为2的幂
    int newSize = 1;
    while (newSize < nSize) {
        newSize <<= 1;
    }
    m_nWindowSize = newSize;
    m_nOverlap = nOverlap;

    InitializeHammingWindow();
    m_windowCorrection = CalculateWindowCorrectionFactor();
}

void CFFTAnalyzer::InitializeHammingWindow()
{
    m_hammingWindow.resize(m_nWindowSize);
    const float a = 2 * 3.1415926f / (m_nWindowSize - 1);
    for (int i = 0; i < m_nWindowSize; ++i) {
        m_hammingWindow[i] = 0.54f - 0.46f * cosf(a * i);
    }
}

int CFFTAnalyzer::GetCasingNo(float* fThreshold,int *iTime)
{ 
    *fThreshold = m_baseThreshold;
    *iTime = m_targetDuration;
    return m_casingCount;
}

void CFFTAnalyzer::ResetBuffers() {
    CSingleLock lock(&m_csData, TRUE);
    m_buffer.clear();
    m_calibrationEnergies.clear();
    m_iCalibrationNo = 0;
}

void CFFTAnalyzer::AddData(float fAmplitude) {
    CSingleLock lock(&m_csData, TRUE);

    // 缓冲区循环管理
    if (m_buffer.size() >= m_nWindowSize * 10) {
        m_buffer.erase(m_buffer.begin(), m_buffer.end() - m_nWindowSize);
    }
    m_buffer.push_back(fAmplitude);

    if (!m_bThresholdCalibrating) {
        while (m_buffer.size() >= m_nWindowSize) {
            ProcessFrame();
            m_buffer.erase(m_buffer.begin(), m_buffer.begin() + (m_nWindowSize - m_nOverlap));
        }
    }
    else m_iCalibrationNo++;        // 计算阈值校验时的采样总数
}

void CFFTAnalyzer::ProcessFrame() {
    std::vector<float> frameReal(m_buffer.begin(), m_buffer.begin() + m_nWindowSize);
    std::vector<float> frameImag(m_nWindowSize, 0.0f);

    // 应用窗函数
    for (int i = 0; i < m_nWindowSize; ++i) {
        frameReal[i] *= m_hammingWindow[i];
    }

    FFT(frameReal, frameImag);

    // 计算频谱
    std::vector<float> spectrum(m_nWindowSize / 2);
    for (int i = 0; i < m_nWindowSize / 2; ++i) {
        spectrum[i] = (sqrtf(frameReal[i] * frameReal[i] + frameImag[i] * frameImag[i])
            / m_nWindowSize) * m_windowCorrection;
    }
    // 实施频域带通滤波（保留目标频段，抑制基线频段）
   // ApplyBandPassFilter(spectrum);

    float energy = CalculateBandEnergy(spectrum);
    // 加权能量计算（增强目标频段权重）
  //  float energy = CalculateWeightedEnergy(spectrum);


    // 动态阈值计算
    // 保存最近一个能量值
    m_energyPeaks.push_back(energy);                            // 将新的能量值添加到能量双端队列的尾部
    if (m_energyPeaks.size() > m_targetDuration)
        m_energyPeaks.pop_front();
    m_iPassNo++;

    // 事件检测
    m_activeCount = (energy > m_baseThreshold) ?
        min(m_activeCount + 1, m_targetDuration) :
        max(m_activeCount - 2, 0);

    if(!m_bTimeCalibrating) //正常监测时
        CheckCasingEvent();
}


bool CFFTAnalyzer::CheckCasingEvent() 
{
    CSingleLock lock(&m_csData, TRUE);
    
    if (m_activeCount >= m_targetDuration) {
        if (m_casingCount == 0) {
          m_activeCount = 0;
          m_casingCount++;
//          m_lastEnergy = std::accumulate(m_energyPeaks.begin(), m_energyPeaks.end(), 0.0f) / m_energyPeaks.size();
        }
        else {
            if (m_iPassNo > m_targetDuration * 5) {
                m_activeCount = 0;
                m_casingCount++;
                m_iPassNo = 0;
            }
        }

        //更新界面油管计算
        std::string result = std::to_string(m_casingCount);
        if (m_editUpdateCallback) m_editUpdateCallback(result);
        return true;
    }
    return false;
}

// 窗函数能量修正因子计算
float CFFTAnalyzer::CalculateWindowCorrectionFactor() 
{
    float windowSum = 0.0f;
    for (auto& w : m_hammingWindow) {
        windowSum += w * w;
    }
    return m_nWindowSize / windowSum; // 能量补偿因子
}


// CalculateBandEnergy实现
float CFFTAnalyzer::CalculateBandEnergy(const std::vector<float>& spectrum) 
{
    float energy = 0.0f;
    for (int i = m_targetStartIndex; i <= m_targetEndIndex; ++i) {

        if (i < static_cast<int>(spectrum.size())) {
            energy += spectrum[i] * spectrum[i];
        }
    }
    return energy *1000; // 转换为mV²量级转换为mV²量级
}


// 校准功能实现
void CFFTAnalyzer::StartEnergyThresholdCalibration(int nSeconds) {
    StopEnergyThresholdCalibration();
    // 清空所有缓冲区
    ResetBuffers();
    m_bThresholdCalibrating = true;

    m_calibThread = std::thread([this, nSeconds]() {
      //  auto startTime = std::chrono::steady_clock::now();
        // 预分配校准数据空间
        m_calibrationEnergies.reserve(nSeconds * (1000 / 5)); // 根据采样率预分配 5ms采样
        int  iSize = nSeconds * 1000 / 5;
        while (m_bThresholdCalibrating) {
            // 同步数据段处理
            int framesToProcess = 0;
            {
                CSingleLock lock(&m_csData, TRUE);
                framesToProcess = m_buffer.size() / m_nWindowSize;
            }

            for (int i = 0; i < framesToProcess; ++i) {
                ProcessCalibrationFrame();
                {
                    CSingleLock lock(&m_csData, TRUE);
                    m_buffer.erase(m_buffer.begin(), m_buffer.begin() + m_nWindowSize);
                }
            }

            // 更新进度
            float progress = (float)(m_iCalibrationNo) / (float)(iSize);
            if (m_calibCallback) m_calibCallback(progress);

            // 检查超时
            if (m_iCalibrationNo >= iSize)  break;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        // 计算统计量
        if (!m_calibrationEnergies.empty()) {
            // 步骤1：排序数据
            std::sort(m_calibrationEnergies.begin(), m_calibrationEnergies.end());
            // 步骤2：计算P95值（排除最高5%的异常值）
            size_t p95_index = m_calibrationEnergies.size() * 0.95;
            float p95_value = m_calibrationEnergies[p95_index];
            // 步骤3：添加安全余量
            m_calibResult.autoThreshold = p95_value * 1.2f; // 20%安全余量
            // 步骤4：记录统计量（调试用）
            m_calibResult.backgroundMean = std::accumulate(m_calibrationEnergies.begin(),
                m_calibrationEnergies.end(), 0.0f)/ m_calibrationEnergies.size();

            float sum = std::accumulate(m_calibrationEnergies.begin(),
                m_calibrationEnergies.end(), 0.0f);
            float mean = sum / m_calibrationEnergies.size();

            float sqSum = std::inner_product(m_calibrationEnergies.begin(),
                m_calibrationEnergies.end(),
                m_calibrationEnergies.begin(), 0.0f);
            m_calibResult.backgroundStd = sqrt(sqSum / m_calibrationEnergies.size() - mean * mean);

            // 应用阈值
            CSingleLock lock(&m_csData, TRUE);
            m_baseThreshold = m_calibResult.autoThreshold;
        }
        m_bThresholdCalibrating = false;
        });
}

void CFFTAnalyzer::StartTimeCalibration(int nSeconds)
{
    /*
    StopTimeCalibration();
    // 清空所有缓冲区
    ResetBuffers();
    m_bTimeCalibrating = true;

    m_calibThread = std::thread([this, nSeconds]() {
        //  auto startTime = std::chrono::steady_clock::now();
          // 预分配校准数据空间
        m_calibrationEnergies.reserve(nSeconds * (1000 / 5)); // 根据采样率预分配 5ms采样
        int  iSize = nSeconds * 1000 / 5;
        while (m_bThresholdCalibrating) {
            // 同步数据段处理
            int framesToProcess = 0;
            {
                CSingleLock lock(&m_csData, TRUE);
                framesToProcess = m_buffer.size() / m_nWindowSize;
            }

            for (int i = 0; i < framesToProcess; ++i) {
                ProcessCalibrationFrame();
                {
                    CSingleLock lock(&m_csData, TRUE);
                    m_buffer.erase(m_buffer.begin(), m_buffer.begin() + m_nWindowSize);
                }
            }

            // 更新进度
            float progress = (float)(m_iCalibrationNo) / (float)(iSize);
            if (m_calibCallback) m_calibCallback(progress);

            // 检查超时
            if (m_iCalibrationNo >= iSize)  break;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        // 计算统计量
        if (!m_calibrationEnergies.empty()) {
            // 步骤1：排序数据
            std::sort(m_calibrationEnergies.begin(), m_calibrationEnergies.end());
            // 步骤2：计算P95值（排除最高5%的异常值）
            size_t p95_index = m_calibrationEnergies.size() * 0.95;
            float p95_value = m_calibrationEnergies[p95_index];
            // 步骤3：添加安全余量
            m_calibResult.autoThreshold = p95_value * 1.2f; // 20%安全余量
            // 步骤4：记录统计量（调试用）
            m_calibResult.backgroundMean = std::accumulate(m_calibrationEnergies.begin(),
                m_calibrationEnergies.end(), 0.0f) / m_calibrationEnergies.size();

            float sum = std::accumulate(m_calibrationEnergies.begin(),
                m_calibrationEnergies.end(), 0.0f);
            float mean = sum / m_calibrationEnergies.size();

            float sqSum = std::inner_product(m_calibrationEnergies.begin(),
                m_calibrationEnergies.end(),
                m_calibrationEnergies.begin(), 0.0f);
            m_calibResult.backgroundStd = sqrt(sqSum / m_calibrationEnergies.size() - mean * mean);

            // 应用阈值
            CSingleLock lock(&m_csData, TRUE);
            m_baseThreshold = m_calibResult.autoThreshold;
        }
        m_bThresholdCalibrating = false;
        });
    */
}

void CFFTAnalyzer::StopEnergyThresholdCalibration()
{
    if (m_calibThread.joinable()) {
        m_bThresholdCalibrating = false;
        m_calibThread.join();
    }
}

void CFFTAnalyzer::StopTimeCalibration()
{
    /*
    if (m_calibThread.joinable()) {
        m_bThresholdCalibrating = false;
        m_calibThread.join();
    }*/
}

void CFFTAnalyzer::ProcessCalibrationFrame()
{
    std::vector<float> frameReal(m_buffer.begin(), m_buffer.begin() + m_nWindowSize);
    std::vector<float> frameImag(m_nWindowSize, 0.0f);

    for (int i = 0; i < m_nWindowSize; ++i) {
        frameReal[i] *= m_hammingWindow[i];
    }

    FFT(frameReal, frameImag);

    // 计算全频段能量
    // 计算特征频段能量（与正常处理一致）
    std::vector<float> spectrum(m_nWindowSize / 2);
    for (int i = 0; i < m_nWindowSize / 2; ++i) {
        spectrum[i] = (sqrtf(frameReal[i] * frameReal[i] + frameImag[i] * frameImag[i]) / m_nWindowSize)
            * m_windowCorrection;
    }
    m_calibrationEnergies.push_back(CalculateBandEnergy(spectrum));
}

// FFT算法实现
void CFFTAnalyzer::FFT(std::vector<float>& real, std::vector<float>& imag) 
{
    const int N = real.size();
    int levels = static_cast<int>(log2(N));

    // 位反转
    for (int i = 0; i < N; ++i) {
        int j = 0;
        for (int k = 0; k < levels; ++k) {
            j |= ((i >> k) & 1) << (levels - k - 1);
        }
        if (j > i) {
            std::swap(real[i], real[j]);
            std::swap(imag[i], imag[j]);
        }
    }

    // 蝶形运算
    for (int size = 2; size <= N; size *= 2) {
        int halfsize = size / 2;
        float angle = -2 * 3.1415926f / size;
        float wtemp = sinf(0.5f * angle);
        float wpr = -2.0f * wtemp * wtemp;
        float wpi = sinf(angle);

        for (int k = 0; k < N; k += size) {
            float wr = 1.0f;
            float wi = 0.0f;
            for (int j = 0; j < halfsize; ++j) {
                int index = k + j + halfsize;
                float tr = wr * real[index] - wi * imag[index];
                float ti = wr * imag[index] + wi * real[index];

                real[index] = real[k + j] - tr;
                imag[index] = imag[k + j] - ti;
                real[k + j] += tr;
                imag[k + j] += ti;

                float wtemp = wr;
                wr = wr * wpr - wi * wpi + wr;
                wi = wi * wpr + wtemp * wpi + wi;
            }
        }
    }
}


FrequencyRange CFFTAnalyzer::AnalyzeMainFrequency(
    const std::vector<float>& signalData,
    std::vector<float>& freqsOut,
    std::vector<float>& spectrumOut)
{
    FrequencyRange result{ 0.0f, 0.0f };
    freqsOut.clear();
    spectrumOut.clear();

    if (signalData.empty()) return result;

    // 1. 固定参数
    const float Fs = 200.0f; // 采样率200Hz
    const int n = [&]() {
        int len = 1;
        while (len < signalData.size()) len <<= 1;
        return min(len, 4096); // 最大4096点
    }();

    // 2. 数据预处理（去直流分量）
    std::vector<float> frame(n, 0.0f);
    float mean = std::accumulate(signalData.begin(), signalData.end(), 0.0f) / signalData.size();
    for (int i = 0; i < min((int)signalData.size(), n); ++i) {
        frame[i] = signalData[i] - mean;
    }

    // 3. 应用汉宁窗
    for (int i = 0; i < n; ++i) {
        frame[i] *= 0.5f * (1 - cosf(2 * 3.1415926f * i / (n - 1)));
    }

    // 4. FFT计算
    std::vector<float> imag(n, 0.0f);
    FFT(frame, imag);

    // 5. 计算频谱（修正归一化系数为n）
    spectrumOut.resize(n / 2);
    for (int i = 0; i < n / 2; ++i) {
        spectrumOut[i] = sqrtf(frame[i] * frame[i] + imag[i] * imag[i]) / n; // 修正为n
    }

    // 6. 生成频率轴
    freqsOut.resize(n / 2);
    for (int i = 0; i < n / 2; ++i) {
        freqsOut[i] = i * Fs / n;
    }

    // 7. 全频段搜索主频
    auto maxIt = std::max_element(spectrumOut.begin(), spectrumOut.end());
    if (maxIt == spectrumOut.end()) return result;

    int peakIndex = std::distance(spectrumOut.begin(), maxIt);
    float peakValue = *maxIt;

    // 8. 计算-3dB范围
    int lower = peakIndex, upper = peakIndex;
    while (lower > 0 && spectrumOut[lower] > peakValue / 1.414f) lower--;
    while (upper < spectrumOut.size() - 1 && spectrumOut[upper] > peakValue / 1.414f) upper++;

    // 9. 返回主频范围
    result.low = freqsOut[max(lower - 1, 0)];
    result.high = freqsOut[min(upper + 1, (int)freqsOut.size() - 1)];

    return result;
}