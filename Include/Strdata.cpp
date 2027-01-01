#include <StrData.h>
#include <tchar.h>
#include <EAF/EAFProgress.h>
#include <System/CheckedRead.h>
#include <System/XStructuredLoad.h>

template <class T>
StrStorageDataMap<T>::StrStorageDataMap(LPCTSTR desc,LPCTSTR root,double version)
{
   m_Root.m_Name = root;
   m_Root.m_Description = desc;
   m_Root.m_Version = version;
   m_Root.m_DataType = StrStorageData<T>::Unit;

   m_pCurrent = &m_Root;
}

template <class T>
void StrStorageDataMap<T>::BeginUnit(LPCTSTR desc,LPCTSTR unit,double version)
{
   StrStorageData<T> node;
   node.m_Name = unit;
   node.m_Description = desc;
   node.m_Version = version;
   node.m_DataType = StrStorageData<T>::Unit;

   m_Root.m_Children.push_back( node );

   m_Prev.push( m_pCurrent );
   m_pCurrent = &m_Root.m_Children.back();
}

template <class T>
void StrStorageDataMap<T>::Property(LPCTSTR propName,StrDataType sdt,void* ptr)
{
   StrStorageData<T> prop;
   prop.m_Name = propName;
   prop.m_DataType = StrStorageData<T>::Prop;
   prop.m_SDT = sdt;
   prop.m_pData = ptr;

   m_pCurrent->m_Children.push_back( prop );
}

template <class T>
void StrStorageDataMap<T>::Callback(typename StrStorageData<T>::CallbackProc pfn,T* obj)
{
   StrStorageData<T> prop;
   prop.m_DataType = StrStorageData<T>::Callback;
   prop.m_pObj = obj;
   prop.m_pfn = pfn;

   m_pCurrent->m_Children.push_back( prop );
}

template <class T>
void StrStorageDataMap<T>::EndUnit()
{
   m_pCurrent = m_Prev.top();
   m_Prev.pop();
}

template <class T>
double StrStorageDataMap<T>::GetVersion()
{
   return m_pCurrent->m_Version;
}

template <class T>
void StrStorageDataMap<T>::Save(WBFL::System::IStructuredSave* pSave, std::shared_ptr<IEAFProgress> pProgress)
{
   CHECK( m_pCurrent == &m_Root );
   CHECK( m_Prev.empty() );

   Save( pSave, m_Root, pProgress );
}

template <class T>
void StrStorageDataMap<T>::Save(WBFL::System::IStructuredSave* pSave, const StrStorageData<T>& data, std::shared_ptr<IEAFProgress> pProgress)
{
   if ( data.m_DataType == StrStorageData<T>::Prop )
   {
      LPCTSTR name = data.m_Name.c_str();
      switch( data.m_SDT )
      {
      case SDT_I4:        pSave->Property( name, *static_cast<const Int32*>(data.m_pData) ); break;
      case SDT_R8:        pSave->Property( name, *static_cast<const Float64*>(data.m_pData) ); break;
      case SDT_STDSTRING: pSave->Property( name, static_cast<const std::_tstring*>(data.m_pData)->c_str() ); break;
      case SDT_BOOL:      pSave->Property( name, *static_cast<const bool*>(data.m_pData) ); break;
      default:            CHECK(false); break; // all other kinds not supported
      }
   }
   else if ( data.m_DataType == StrStorageData<T>::Callback )
   {
      (*data.m_pfn)(pSave,nullptr,pProgress,data.m_pObj);
   }
   else
   {
      if ( pProgress )
      {
         pProgress->UpdateMessage( (_T("Saving ") + data.m_Description).c_str() );
      }

      pSave->BeginUnit( data.m_Name.c_str(), data.m_Version );

      for(const auto& child_data : data.m_Children)
      {
         Save( pSave, child_data, pProgress );
      }

      pSave->EndUnit();
   }
}

template <class T>
void StrStorageDataMap<T>::Load(WBFL::System::IStructuredLoad* pLoad, std::shared_ptr<IEAFProgress> pProgress)
{
   CHECK( m_pCurrent == &m_Root );
   CHECK( m_Prev.empty() );

   Load( pLoad, m_Root, pProgress );
}

template <class T>
void StrStorageDataMap<T>::Load(WBFL::System::IStructuredLoad* pLoad, const StrStorageData<T>& data, std::shared_ptr<IEAFProgress> pProgress)
{
   if ( data.m_DataType == StrStorageData<T>::Prop )
   {
      LPCTSTR name = data.m_Name.c_str();
      switch( data.m_SDT )
      {
      case SDT_I4:        WBFL::System::Read( pLoad, name, static_cast<Int32*>(data.m_pData) ); break;
      case SDT_R8:        WBFL::System::Read( pLoad, name, static_cast<Float64*>(data.m_pData) ); break;
      case SDT_STDSTRING: WBFL::System::Read( pLoad, name, static_cast<std::_tstring*>(data.m_pData) ); break;
      case SDT_BOOL:      WBFL::System::Read( pLoad, name, static_cast<bool*>(data.m_pData) ); break;
      default:            CHECK(false); break; // all other kinds not supported
      }
   }
   else if ( data.m_DataType == StrStorageData<T>::Callback )
   {
      (*data.m_pfn)(nullptr,pLoad,pProgress,data.m_pObj);
   }
   else
   {
      if ( pProgress )
      {
         pProgress->UpdateMessage( (_T("Loading ") + data.m_Description).c_str() );
      }

      const double file_ver = WBFL::System::BeginRequiredUnit( pLoad, data.m_Name.c_str() );
      if ( data.m_Version < file_ver )
      {
         THROW_LOAD(BadVersion,pLoad); // the file is from a newer version of the program
      }

      for(const auto& child_data : data.m_Children)
      {
         Load( pLoad, child_data, pProgress );
      }

      pLoad->EndUnit();
   }
}

#define BEGIN_STRSTORAGEMAP(cls,name,version) \
                                            bool cls::_LoadMap() { \
                                            _strstgmap = std::make_unique<StrStorageDataMap<cls>>(TEXT(""),(name),(version));

#define BEGIN_UNIT(name,desc,version) _strstgmap->BeginUnit((desc),(name),(version));
#define PROPERTY(name,type,var) _strstgmap->Property((name),(type),(void*)(&var));
#define PROP_CALLBACK(fn) _strstgmap->Callback( &(fn), this );
#define END_UNIT _strstgmap->EndUnit();
#define END_STRSTORAGEMAP return true; }

#define STRSTG_LOAD(_ptr,_prog) _LoadMap(); _strstgmap->Load( (_ptr), (_prog) );
#define STRSTG_SAVE(_ptr,_prog) _LoadMap(); _strstgmap->Save( (_ptr), (_prog) );
