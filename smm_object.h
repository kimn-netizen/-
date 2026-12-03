//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type */
#define SMMNODE_TYPE_LECTURE        0   //강의
#define SMMNODE_TYPE_RESTAURANT     1   //식당
#define SMMNODE_TYPE_LABORATORY     2   //실험실
#define SMMNODE_TYPE_HOME           3   //집
#define SMMNODE_TYPE_GOTOLAB        4   //실험 (실험실로 이동)
#define SMMNODE_TYPE_FOODCHANCE     5   //보충 찬스
#define SMMNODE_TYPE_FESTIVAL       6   //축제
#define SMMNODE_TYPE_MAX            7

/* grade */
#define SMMNODE_GRADE_APLUS         0
#define SMMNODE_GRADE_AZERO         1
#define SMMNODE_GRADE_AMINUS        2
#define SMMNODE_GRADE_BPLUS         3
#define SMMNODE_GRADE_BZERO         4
#define SMMNODE_GRADE_BMINUS        5
#define SMMNODE_GRADE_CPLUS         6
#define SMMNODE_GRADE_CZERO         7
#define SMMNODE_GRADE_CMINUS        8
#define SMMNODE_GRADE_MAX           9


//object generation
//  보드 노드, 음식카드, 축제카드, 수강 이력을 모두 같은 형태의 객체로 생성
//  - 보드 노드 : (이름, 노드유형, 학점, 에너지, 0)
//  - 음식카드  : (음식이름, 0, 0, 보충에너지, 0)
//  - 축제카드  : (미션내용, 0, 0, 0, 0)
//  - 수강이력  : (강의이름, 강의유형, 학점, 에너지, 성적)
void* smmObj_genObject(const char* name, int type, int credit, int energy, int grade);

//member retrieving
const char* smmObj_getObjectName(void* ptr);
int smmObj_getObjectType(void* ptr);
int smmObj_getObjectCredit(void* ptr);
int smmObj_getObjectEnergy(void* ptr);
int smmObj_getObjectGrade(void* ptr);

//element to string
const char* smmObj_getTypeName(int type);
const char* smmObj_getGradeName(int grade);

#endif /* smm_object_h */
