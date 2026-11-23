#ifndef TESTRUNNER_H
#define TESTRUNNER_H

#include <QString>

// 自动化验证：覆盖数据完整性、异常场景以及增删改查后的数据一致性
int runSelfTest(const QString &outputPath);

#endif // TESTRUNNER_H
