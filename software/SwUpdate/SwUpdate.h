// SwUpdate.h : main header file for the SWUPDATE application
//

#if !defined(AFX_SWUPDATE_H__0194AF7D_90DC_420A_B24F_A53A5D8C3334__INCLUDED_)
#define AFX_SWUPDATE_H__0194AF7D_90DC_420A_B24F_A53A5D8C3334__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols

#define LANGUAGE_ENGLISH    0

/////////////////////////////////////////////////////////////////////////////
// CSwUpdateApp:
// See SwUpdate.cpp for the implementation of this class
//

class CSwUpdateApp : public CWinApp
{
public:
	CSwUpdateApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSwUpdateApp)
	public:
	virtual BOOL InitInstance();
	//}}AFX_VIRTUAL

// Implementation

	//{{AFX_MSG(CSwUpdateApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SWUPDATE_H__0194AF7D_90DC_420A_B24F_A53A5D8C3334__INCLUDED_)
