
// CasingDlg.h: 头文件
//

#pragma once
#include "st_curve.h"
//#include <vector>
#include "FFTAnalyzer.h"

using namespace std;

#define  WM_UPDATE_CALIB_PROGRESS (WM_USER + 1)
// CCasingDlg 对话框
class CCasingDlg : public CDialogEx
{
// 构造
public:
	CCasingDlg(CWnd* pParent = nullptr);	// 标准构造函数

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_CASING_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持
	UINT_PTR m_nTimerID1;			// 定时器1
	UINT_PTR m_nTimerID2;			// 定时器2

	CFile m_fData;					// 文件指针
	unsigned int m_iReadNo;			// 当前从文件中读取的点数
	CFFTAnalyzer m_Analyzer;		// 算法接口

// 实现
protected:
	HICON m_hIcon;

	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnTimer(UINT_PTR nIDEvent);

	DECLARE_MESSAGE_MAP()

public:
	afx_msg void OnDestroy();
	afx_msg void OnBnClickedReadDataBtn();	// 读文件
	afx_msg void OnBnClickedButton1();		// 文件定位
	afx_msg void OnBnClickedButton2();		// 参数设置
	afx_msg void OnBnClickedButton3();		// 初始化
	afx_msg void OnBnClickedButton4();		// 阈值校验
	afx_msg void OnBnClickedButton5();		// 打开文件
	afx_msg void OnBnClickedButton6();		// 频率测试
	afx_msg void OnBnClickedCheck1();		// 是否绘图
	afx_msg LRESULT OnUpdateCalibProgress(WPARAM wp, LPARAM lp);	// 算法返回的消息响应

	CST_Curve m_STCurve;
	BOOL m_bRead;
	BOOL m_bSaveRead;
	BOOL m_bCalibration;

	// 控件相关
	BOOL  m_bDraw;				// 是否绘图
	float m_fEnergy;			// 界面 能量阈值		
	int   m_iLastTime;			// 界面 持续时长
	int   m_iFrequencyLow;		// 界面 特征频率低值
	int   m_iFrequencyHigh;		// 界面 特征频率高值
	int   m_iWindowsSize;		// 界面 开窗值
	int   m_iWindowOver;		// 界面 窗口重复值
	int	  m_iNo;				// 界面显示油管数量
	int m_iCalTime;				// 界面校验时间
	unsigned int m_uDot;		// 界面 文件定位值
	CProgressCtrl m_progressCalib; 
	CStatic m_StaticResult;
	CButton m_btnReadFile;
	afx_msg void OnBnClickedButton7();
	int m_iCalCasingNo;
};
