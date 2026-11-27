
#ifndef DBGTL_CHKSTACK_H
#define DBGTL_CHKSTACK_H

#ifndef DBGTL_CHKSTACK_ENABLE
#define DBGTL_CHKSTACK_ENABLE       0
#endif

//////////////////////////////////////////////////////////////////////////
#if DBGTL_CHKSTACK_ENABLE > 0

void dbgtl_chkstack( void );
void dbgtl_stastack( void );

#define DBGTL_CHKSTACK     dbgtl_chkstack()
#define DBGTL_STASTACK     dbgtl_stastack()

#else

#define DBGTL_CHKSTACK
#define DBGTL_STASTACK

#endif

#endif  // DBGTL__CHKSTACK_H
