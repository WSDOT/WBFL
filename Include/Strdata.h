#pragma once

#include <memory>
#include <stack>
#include <string>
#include <vector>
#include <System/IStructuredLoad.h>
#include <System/IStructuredSave.h>

class IEAFProgress;

/// The types of the properties in a storage map
enum StrDataType
{
   SDT_NODE,      ///< a unit or a callback, not a property
   SDT_I4,        ///< a 32-bit integer, or an enumeration that is stored as one
   SDT_R8,        ///< a Float64
   SDT_STDSTRING, ///< a std::_tstring
   SDT_BOOL       ///< a bool
};

/// One item of a storage map: a unit, a property, or a callback that saves and loads what a map can't describe
template <class T>
struct StrStorageData
{
   /// Saves if the first argument isn't nullptr, otherwise loads with the second one.
   /// Failures are thrown: WBFL::System::XStructuredSave and WBFL::System::XStructuredLoad.
   using CallbackProc = void (*)(WBFL::System::IStructuredSave*, WBFL::System::IStructuredLoad*, std::shared_ptr<IEAFProgress>, T*);

   enum DataType { Unit, Prop, Callback };

   std::_tstring m_Name;
   std::_tstring m_Description;
   double m_Version = -1;
   DataType m_DataType = Prop;
   StrDataType m_SDT = SDT_NODE;
   void* m_pData = nullptr;
   T* m_pObj = nullptr;
   CallbackProc m_pfn = nullptr;
   std::vector<StrStorageData<T>> m_Children;
};

/// Describes how the data of class T is arranged in a file, and saves and loads it
template <class T>
class StrStorageDataMap
{
public:
   StrStorageDataMap(LPCTSTR desc,LPCTSTR root,double version);
   void BeginUnit(LPCTSTR desc,LPCTSTR unit,double version);
   void Property(LPCTSTR prop,StrDataType sdt,void* ptr);
   void Callback(typename StrStorageData<T>::CallbackProc pfn,T* obj);
   void EndUnit();
   double GetVersion();

   /// Throws WBFL::System::XStructuredSave if the data can't be saved
   void Save(WBFL::System::IStructuredSave* pSave, std::shared_ptr<IEAFProgress> pProgress);

   /// Throws WBFL::System::XStructuredLoad if something is missing or can't be read (MissingProperty, BadValue), or if a unit is from
   /// a newer version of the program (BadVersion)
   void Load(WBFL::System::IStructuredLoad* pLoad, std::shared_ptr<IEAFProgress> pProgress);

private:
   StrStorageData<T> m_Root;
   StrStorageData<T>* m_pCurrent;
   std::stack<StrStorageData<T>*> m_Prev;

   void Save(WBFL::System::IStructuredSave* pSave, const StrStorageData<T>& data, std::shared_ptr<IEAFProgress> pProgress);
   void Load(WBFL::System::IStructuredLoad* pLoad, const StrStorageData<T>& data, std::shared_ptr<IEAFProgress> pProgress);
};

#define DECLARE_STRSTORAGEMAP(cls) \
   std::unique_ptr<StrStorageDataMap<cls> > _strstgmap; \
   bool _LoadMap();
