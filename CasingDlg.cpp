
// CasingDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "Casing.h"
#include "CasingDlg.h"
#include "afxdialogex.h"




#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// 用于应用程序“关于”菜单项的 CAboutDlg 对话框

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

// 实现
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// CCasingDlg 对话框
CCasingDlg::CCasingDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_CASING_DIALOG, pParent)
	, m_bRead(FALSE)
	, m_bSaveRead(FALSE)
	, m_bCalibration(FALSE)
	, m_iReadNo(0)
	, m_iNo(0)
	, m_fEnergy(0.00041f)
	, m_iLastTime(18)
	, m_iFrequencyLow(13)
	, m_iFrequencyHigh(19)
	, m_iWindowsSize(128)
	, m_iWindowOver(64)
	, m_uDot(0)
	, m_bDraw(TRUE)
	, m_iCalTime(10)
	, m_iCalCasingNo(25)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CCasingDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_IPLOTX, m_STCurve);
	DDX_Control(pDX, IDC_PROGRESS1, m_progressCalib);
	DDX_Control(pDX, IDC_MESSAGE_STATIC, m_StaticResult);

	DDX_Text(pDX, IDC_EDIT1, m_fEnergy);
	DDX_Text(pDX, IDC_EDIT3, m_iLastTime);
	DDX_Text(pDX, IDC_EDIT5, m_iFrequencyLow);
	DDX_Text(pDX, IDC_EDIT4, m_iFrequencyHigh);
	DDX_Text(pDX, IDC_EDIT2, m_iWindowsSize);
	DDX_Text(pDX, IDC_EDIT6, m_iWindowOver);
	DDX_Text(pDX, IDC_CASING_NO_EDIT, m_iNo);
	DDX_Text(pDX, IDC_EDIT8, m_uDot);
	DDX_Control(pDX, IDC_READ_DATA_BTN, m_btnReadFile);
	DDX_Text(pDX, IDC_EDIT7, m_iCalTime);
	DDX_Text(pDX, IDC_EDIT9, m_iCalCasingNo);
}

BEGIN_MESSAGE_MAP(CCasingDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_TIMER()
	ON_WM_DESTROY()
	ON_BN_CLICKED(IDC_BUTTON1, &CCasingDlg::OnBnClickedButton1)
	ON_BN_CLICKED(IDC_BUTTON2, &CCasingDlg::OnBnClickedButton2)
	ON_BN_CLICKED(IDC_BUTTON3, &CCasingDlg::OnBnClickedButton3)
	ON_BN_CLICKED(IDC_BUTTON4, &CCasingDlg::OnBnClickedButton4)
	ON_BN_CLICKED(IDC_BUTTON5, &CCasingDlg::OnBnClickedButton5)
	ON_BN_CLICKED(IDC_BUTTON6, &CCasingDlg::OnBnClickedButton6)
	ON_BN_CLICKED(IDC_BUTTON7, &CCasingDlg::OnBnClickedButton7)
	ON_BN_CLICKED(IDC_READ_DATA_BTN, &CCasingDlg::OnBnClickedReadDataBtn)
	ON_BN_CLICKED(IDC_CHECK1, &CCasingDlg::OnBnClickedCheck1)
	ON_MESSAGE(WM_UPDATE_CALIB_PROGRESS, &CCasingDlg::OnUpdateCalibProgress)
END_MESSAGE_MAP()


// CCasingDlg 消息处理程序
void CCasingDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == 1)
	{
		// 定时器ID为1的处理代码
		// 例如读取数据、更新界面等
		if (m_bRead) {
			float f[200] = { 0.0f };
			int nBytesRead = 0;
			nBytesRead = m_fData.Read(&f, sizeof(f));

			int iReadNo = nBytesRead / sizeof(float);
			if (iReadNo<1) {
				if (!m_Analyzer.IsThresholdCalibrating()) {
					m_bRead = FALSE;
					m_btnReadFile.SetWindowText(_T("读文件"));
				}
			}
			else {
				for (int i = 0; i < iReadNo; i++) {
					m_Analyzer.AddData(f[i]);
					m_iReadNo++;
					// 添加绘图程序
					m_STCurve.AddMainData2(1, m_iReadNo*5, f[i], 0, 0, TRUE);
				}
				if (m_iReadNo > 5000) {
					long curveLength = m_STCurve.GetCurveLength(1);
					int iDel = curveLength - 5000;
					m_STCurve.DelRange2(1, 0, iDel, FALSE, TRUE);
				}
				if (m_bDraw) {
					m_STCurve.SetBeginTime2((m_iReadNo - 5000) * 5);
					m_STCurve.Refresh();
				}
				CString str;
				str.Format(_T("%d"), m_iReadNo);
				SetDlgItemText(IDC_EDIT8, str);
			}
		}
	}
	if (nIDEvent == 2) {
		if (m_bCalibration) {
			float fCal[20] = { 0.0f };
			int nBytesRead = 0;
			nBytesRead = m_fData.Read(&fCal, sizeof(fCal));
			if (nBytesRead < 1) {
				if (!m_Analyzer.IsThresholdCalibrating()) {
					m_bRead = m_bSaveRead;
					m_Analyzer.StopEnergyThresholdCalibration();
				}
			}
			else {
				int iNo = nBytesRead / sizeof(float);
				for (int i = 0; i < iNo; i++) {
					m_Analyzer.AddData(fCal[i]);
					m_iReadNo++;
					// 添加绘图程序
					m_STCurve.AddMainData2(1, m_iReadNo * 5, fCal[i], 0, 0, TRUE);
				}
				if (m_iReadNo > 5000) {
					long curveLength = m_STCurve.GetCurveLength(1);
					int iDel = curveLength - 5000;
					m_STCurve.DelRange2(1, 0, iDel, FALSE, TRUE);
				}
				if (m_bDraw) {
					m_STCurve.SetBeginTime2((m_iReadNo - 5000) * 5);
					m_STCurve.Refresh();
				}
				CString str;
				str.Format(_T("%d"), m_iReadNo);
				SetDlgItemText(IDC_EDIT8, str);
			}
		}
	}
	CDialogEx::OnTimer(nIDEvent);
}

// 进度更新
LRESULT CCasingDlg::OnUpdateCalibProgress(WPARAM wp, LPARAM lp)
{
	if (wp == 0) {
		m_progressCalib.SetPos((int)lp);

		if (lp >= 100) {
			auto result = m_Analyzer.GetCalibrationResult();
			CString str;
			str.Format(_T("校准完成!均值：%.4f,标准差：%.4f,阈值：%.4f"),
				result.backgroundMean,
				result.backgroundStd,
				result.autoThreshold);
			m_StaticResult.SetWindowText(str);
			m_fEnergy = result.autoThreshold;
			m_bCalibration = FALSE;
			m_bRead = m_bSaveRead;
			m_uDot = m_iReadNo;
			UpdateData(FALSE);
		}
	}
	if (wp == 1) {	
		m_iNo = m_Analyzer.GetCasingNo(&m_fEnergy,&m_iLastTime);
		CString str;
		str.Format(_T("%d"), m_iNo);
		SetDlgItemText(IDC_CASING_NO_EDIT, str);
		str.Format(_T("%.5f"), m_fEnergy);
		SetDlgItemText(IDC_EDIT1, str);
	}

	return 0;
}

BOOL CCasingDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 将“关于...”菜单项添加到系统菜单中。

	// IDM_ABOUTBOX 必须在系统命令范围内。
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// 设置此对话框的图标。  当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	// TODO: 在此添加额外的初始化代码
	// 傅立叶变换参数初始化
	m_Analyzer.SetWindowParams(m_iWindowsSize, m_iWindowOver);  // 1秒窗口，50%重叠
	m_Analyzer.SetFrequencyBand(m_iFrequencyLow, m_iFrequencyHigh);    // 8-15Hz特征频段
	m_Analyzer.SetThreshold(m_fEnergy);          // 初始能量阈值
	m_Analyzer.SetTargetDuration(m_iLastTime);   // 55秒目标持续时间
//	m_Analyzer.SetCalibrationCallback([this](float progress) {
//		PostMessage(WM_UPDATE_CALIB_PROGRESS, (WPARAM)(progress * 100), 0);
//		});
	m_Analyzer.SetCalibrationCallback([this](float progress) {
		PostMessage(WM_UPDATE_CALIB_PROGRESS, 0, (LPARAM)(progress * 100));
		});

	m_Analyzer.SetEditUpdateCallback([this](const std::string& content) {
		CString strContent(content.c_str());
		PostMessage(WM_UPDATE_CALIB_PROGRESS, 1, (LPARAM)strContent.GetBuffer());
		});

	m_progressCalib.SetRange(0, 100);

	// 绘图控件初始化
	m_STCurve.SetCurveTitle(_T("Vibration Amplitude"));
	m_STCurve.EnableHelpTip(0);			// 不显示帮助信息
	m_STCurve.EnablePreview(0);			// 关闭全局预览窗口
	m_STCurve.SetMoveMode(0);			// 不能使用鼠标拖动曲线 	
	m_STCurve.SetShowMode(128);			// 横坐标为数值而不是时间
	m_STCurve.SetHUnit(_T("​ms"));		// 设置横坐标单位
	m_STCurve.SetBeginTime2(0);			// 横坐标起始值
	m_STCurve.SetTimeSpan(500);			// 横坐标步长
	m_STCurve.SetHInterval(9);

	m_STCurve.SetUnit(_T("幅值(​m/s²)"));	// 纵坐标单位
	m_STCurve.SetBeginValue(0.0f);		// 纵坐标起始值
	m_STCurve.SetValueStep(0.2f);		// 纵坐标刻度步长
	m_STCurve.SetVInterval(4);			// 纵坐标刻度显示步长 

	m_STCurve.SetMaxLength(5000, 10);
	m_STCurve.AddLegend(1, _T("Acceleration"), (unsigned long)RGB(180, 180, 180), PS_SOLID, 2, (unsigned long)RGB(0, 0, 0),	// 给AC示波器添加一条曲线
		255,							// BrushStaly:当为255时，不填充柱状图。 
		3,								// CurveMode:3平滑曲线
		0,								// NodeMode:0不显示节点
		0xFF, FALSE);

	m_STCurve.AddLegend(2, _T("Frequency"), (unsigned long)RGB(255, 0, 0), PS_SOLID, 2, (unsigned long)RGB(0, 0, 0),	// 给AC示波器添加一条曲线
		255,							// BrushStaly:当为255时，不填充柱状图。 
		3,								// CurveMode:3平滑曲线
		0,								// NodeMode:0不显示节点
		0xFF, FALSE);	
	m_STCurve.AddLegend(3, _T("A"), (unsigned long)RGB(0, 255, 0), PS_SOLID, 2, (unsigned long)RGB(0, 0, 0),	// 给AC示波器添加一条曲线
			255,							// BrushStaly:当为255时，不填充柱状图。 
			3,								// CurveMode:3平滑曲线
			0,								// NodeMode:0不显示节点
			0xFF, FALSE);

	// 数据文件初始化
/*	CString strFileName;
	strFileName.Format(_T("E:\\20250314营88侧斜1.dat"));
	if (m_fData.m_hFile == CFile::hFileNull) {
		if (!m_fData.Open(strFileName, CFile::modeRead | CFile::typeBinary))
		{
			AfxMessageBox(_T("文件打开错误"));
			return FALSE;
		}
	}*/

	// 定时器初始化
	m_nTimerID1 = SetTimer(1, 3, NULL);
	if (m_nTimerID1 == 0)
	{
		AfxMessageBox(_T("定时器1设置失败！"));
		return FALSE;
	}

	m_nTimerID2 = SetTimer(2, 100, NULL);
	if (m_nTimerID2 == 0)
	{
		AfxMessageBox(_T("定时器2设置失败！"));
		return FALSE;
	}


	CheckDlgButton(IDC_CHECK1, BST_CHECKED);

	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void CCasingDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

// 如果向对话框添加最小化按钮，则需要下面的代码
//  来绘制该图标。  对于使用文档/视图模型的 MFC 应用程序，
//  这将由框架自动完成。

void CCasingDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 用于绘制的设备上下文

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 使图标在工作区矩形中居中
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 绘制图标
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

//当用户拖动最小化窗口时系统调用此函数取得光标
//显示。
HCURSOR CCasingDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


// 读文件按钮
void CCasingDlg::OnBnClickedReadDataBtn()
{
	// TODO: 在此添加控件通知处理程序代码
	m_bRead = !m_bRead;
	if (m_bRead) m_btnReadFile.SetWindowText(_T("停止"));
	else m_btnReadFile.SetWindowText(_T("读文件"));
}

void CCasingDlg::OnDestroy()
{
	CDialogEx::OnDestroy();

	// TODO: 在此处添加消息处理程序代码
	if (m_nTimerID1 != 0)
	{
		KillTimer(m_nTimerID1);
		m_nTimerID1 = 0;
	}
	if (m_nTimerID2 != 0)
	{
		KillTimer(m_nTimerID2);
		m_nTimerID2 = 0;
	}
	if (m_fData.m_hFile != CFile::hFileNull)
		m_fData.Close();
}

// 绘图选择
void CCasingDlg::OnBnClickedCheck1()
{
	// TODO: 在此添加控件通知处理程序代码
	m_bDraw = !m_bDraw;
}

// 文件定位按钮
void CCasingDlg::OnBnClickedButton1()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData(true);
	if (m_fData.m_hFile != CFile::hFileNull)
		m_fData.Seek(sizeof(float) * m_uDot, CFile::begin);
	m_iReadNo = m_uDot;
	if (m_iReadNo > 5000) {
		m_STCurve.SetBeginTime2(m_iReadNo*5);
		m_STCurve.DelRange2(1, 0, (m_iReadNo), FALSE, TRUE);
	}
	else {
		m_STCurve.SetBeginTime2(0);
	}
}

// 参数设置按钮
void CCasingDlg::OnBnClickedButton2()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData(TRUE);
	CSingleLock lock(&m_Analyzer.m_csData, TRUE);
	// 修改窗口参数（窗口大小=采样率×时间，重叠建议50%）
	m_Analyzer.SetWindowParams(m_iWindowsSize, m_iWindowOver);  // 1秒窗口（200 samples）

	// 调整特征频段（单位：Hz）
	m_Analyzer.SetFrequencyBand(m_iFrequencyLow, m_iFrequencyHigh);

	// 设置能量阈值（典型范围：500-3000）
	m_Analyzer.SetThreshold(m_fEnergy);

	// 设置目标持续时间（秒）
	m_Analyzer.SetTargetDuration(m_iLastTime);

}

// 初始化
void CCasingDlg::OnBnClickedButton3()
{
	// TODO: 在此添加控件通知处理程序代码

	m_Analyzer.SetCasingNo(0);
	m_iReadNo = 0;
	if (m_fData.m_hFile != CFile::hFileNull)
		m_fData.Seek(m_iReadNo *sizeof(float), CFile::begin);
	m_iNo = 0;
	CString str;
	str.Format(_T("%d"), m_iNo);
	SetDlgItemText(IDC_CASING_NO_EDIT, str);
	SetDlgItemText(IDC_EDIT8, _T("0"));

	m_STCurve.DelRange2(1, 0, -1, FALSE, TRUE);
	m_STCurve.SetBeginTime2(0);
}

// 校验阈值
void CCasingDlg::OnBnClickedButton4()
{
	// TODO: 在此添加控件通知处理程序代码
	if (m_Analyzer.IsThresholdCalibrating()) return;
	UpdateData(TRUE);
	m_bSaveRead = m_bRead; 
	m_bRead = FALSE;
	m_bCalibration = TRUE;
	m_progressCalib.SetPos(0);
	m_StaticResult.SetWindowText(_T("校准进行中..."));
	m_Analyzer.ResetBuffers();
	m_Analyzer.StartEnergyThresholdCalibration(m_iCalTime); // 10秒校准
}

// 打开文件按钮
void CCasingDlg::OnBnClickedButton5()
{
	// TODO: 在此添加控件通知处理程序代码
		// 如果之前的文件已经打开，关闭它
	if (m_fData.m_hFile != CFile::hFileNull)
	{
		try
		{
			m_fData.Close();
		}
		catch (CFileException* e)
		{
			e->ReportError();
			e->Delete();
			return;
		}
	}

	// 打开文件对话框
	CFileDialog fileDlg(TRUE, _T("dat"), NULL, OFN_FILEMUSTEXIST | OFN_HIDEREADONLY, _T("数据文件 (*.dat)|*.dat||"), this);
	if (fileDlg.DoModal() == IDOK)
	{
		CString filePath = fileDlg.GetPathName();

		try
		{
			// 打开新文件
			m_fData.Open(filePath, CFile::modeRead | CFile::typeBinary);
			// 这里可以添加打开文件成功后的其他操作
		}
		catch (CFileException* e)
		{
			e->ReportError();
			e->Delete();
		}
	}
}

// 频率测试按钮
void CCasingDlg::OnBnClickedButton6()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData(TRUE); // 获取界面输入参数
// 1. 从文件读取数据（示例读取1024点）
	const int numPoints = 1024;
	std::vector<float> signalData(numPoints);
	UINT bytesRead = m_fData.Read(signalData.data(), sizeof(float) * numPoints);

	// 错误处理
	if (bytesRead != sizeof(float) * numPoints) {
		AfxMessageBox(_T("数据读取失败！"));
		return;
	}

	// 2. 执行主频分析
	std::vector<float> freqs, spectrum;
	FrequencyRange mainFreq = m_Analyzer.AnalyzeMainFrequency(signalData, freqs, spectrum);
/*
	// 3. 绘制频谱图
	if (!freqs.empty() && !spectrum.empty()) {
		// 清空旧数据
		m_STCurve.DelRange2(2, 0, -1, FALSE, TRUE);
		m_STCurve.DelRange2(3, 0, -1, FALSE, TRUE);

		// 添加频谱曲线（ID=2）
		for (size_t i = 0; i < freqs.size(); ++i) {
			m_STCurve.AddMainData2(2, freqs[i], spectrum[i], 0, 0, TRUE);
		}

		// 标记主频范围（ID=3，红色横线）
		m_STCurve.AddMainData2(3, mainFreq.low,		0, 0, 0,  TRUE);
		m_STCurve.AddMainData2(3, mainFreq.high,	0, 0, 0,  TRUE);
	}*/

	// 4. 显示结果
	CString msg;
	msg.Format(_T("主频范围：%.4f Hz - %.4f Hz"), mainFreq.low, mainFreq.high);
	m_StaticResult.SetWindowText(msg);
}


// 时间校验按钮
void CCasingDlg::OnBnClickedButton7()
{
	// TODO: 在此添加控件通知处理程序代码
	if (m_Analyzer.IsThresholdCalibrating()) return;
	UpdateData(TRUE);
	m_bSaveRead = m_bRead;
	m_bRead = FALSE;
	m_bCalibration = TRUE;
	m_progressCalib.SetPos(0);
	m_StaticResult.SetWindowText(_T("校准进行中..."));
	m_Analyzer.ResetBuffers();
	m_Analyzer.StartEnergyThresholdCalibration(m_iCalTime); // 校准
}
