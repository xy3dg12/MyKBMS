#if !defined(AFX_MYKBMS_HELP_H__E9FAAC54_D824_4FE3_8380_7E58622F2E50__INCLUDED_)
#define AFX_MYKBMS_HELP_H__E9FAAC54_D824_4FE3_8380_7E58622F2E50__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// MyKBMS_Help.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// MyKBMS_Help dialog

class MyKBMS_Help : public CDialog
{
// Construction
public:
	MyKBMS_Help(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(MyKBMS_Help)
	enum { IDD = IDD_MYKBMS_HELP };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(MyKBMS_Help)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(MyKBMS_Help)
	virtual BOOL OnInitDialog();
	afx_msg void OnSelchangeTab1(NMHDR* pNMHDR, LRESULT* pResult);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_MYKBMS_HELP_H__E9FAAC54_D824_4FE3_8380_7E58622F2E50__INCLUDED_)
