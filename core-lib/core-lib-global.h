#ifndef CORELIBGLOBAL_H
#define CORELIBGLOBAL_H

#include <QtCore/QtGlobal>

#if defined(CORE_LIB_LIBRARY)
#define CORE_LIB_EXPORT Q_DECL_EXPORT
#else
#define CORE_LIB_EXPORT Q_DECL_IMPORT
#endif

#endif // CORELIBGLOBAL_H
