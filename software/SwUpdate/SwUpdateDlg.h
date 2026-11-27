// SwUpdateDlg.h : header file
//

#if !defined(AFX_SWUPDATEDLG_H__261607E2_D1D6_49C7_AB03_71C974736AA3__INCLUDED_)
#define AFX_SWUPDATEDLG_H__261607E2_D1D6_49C7_AB03_71C974736AA3__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

/////////////////////////////////////////////////////////////////////////////
// CSwUpdateDlg dialog

class CSwUpdateDlg : public CDialog
{
// Construction
public:
	CSwUpdateDlg(CWnd* pParent = NULL);	// standard constructor
    int ParseDispConfig( void );

// Dialog Data
	//{{AFX_DATA(CSwUpdateDlg)
	enum { IDD = IDD_SWUPDATE_DIALOG };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSwUpdateDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	//{{AFX_MSG(CSwUpdateDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnUpdateApp();
	afx_msg void OnWriteCfg();
	afx_msg void OnReadCfg();
	afx_msg void OnGetKeycode();
	afx_msg void OnUpdateUsb();
	afx_msg void OnGotoBoot();
	afx_msg void OnRestoreCfg();
	afx_msg void OnSaveCfg();
	afx_msg void OnUpdateBoot();
	afx_msg void OnHelp();
	afx_msg void OnCheck5();
	afx_msg void OnCheck1();
	afx_msg void OnCheck8();
	afx_msg void OnReleasedcaptureSlider3(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnGetVersion();
	afx_msg void OnGetBatVol();
	afx_msg void OnDisStaFlash();
	afx_msg void OnWriteKeyCodeLayer();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SWUPDATEDLG_H__261607E2_D1D6_49C7_AB03_71C974736AA3__INCLUDED_)
