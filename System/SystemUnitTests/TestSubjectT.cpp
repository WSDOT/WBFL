#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>
#include <System/SubjectT.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace SystemUnitTests
{
   class TestSubject;

   class TestObserver
   {
   public:
      void Update(TestSubject& subject, Int32 hint);
      int Count = 0;
      Int32 Hint = 0;
      TestSubject* pSubject = nullptr;
      bool bDetach = false;
   };

   class TestSubject : public SubjectT<TestObserver, TestSubject>
   {
   public:
      int Value = 0;
   };

   void TestObserver::Update(TestSubject& subject, Int32 hint)
   {
      Count++;
      Hint = hint;
      pSubject = &subject;
      if (bDetach) subject.Detach(*this);
   }

   TEST_CLASS(TestSubjectT)
   {
   public:
      TEST_METHOD(Notify_OncePerObserver)
      {
         TestSubject subject;
         TestObserver a, b;
         Assert::IsTrue(subject.Attach(a));
         Assert::IsTrue(subject.Attach(a));
         Assert::IsTrue(subject.Attach(b));
         subject.Notify(5);
         Assert::AreEqual(1, a.Count);
         Assert::AreEqual(1, b.Count);
         Assert::AreEqual((Int32)5, a.Hint);
         Assert::IsTrue(&subject == a.pSubject);
      }

      TEST_METHOD(Detach_UndoesOneAttach)
      {
         // PGSuper attaches its observer once for each use of a library entry and detaches it when a use ends
         TestSubject subject;
         TestObserver a, b;
         Assert::IsFalse(subject.Detach(a));
         subject.Attach(a);
         subject.Attach(b);
         subject.Attach(a);

         Assert::IsTrue(subject.Detach(a));
         subject.Notify();
         Assert::AreEqual(1, a.Count); // still one use

         Assert::IsTrue(subject.Detach(a));
         subject.Notify();
         Assert::AreEqual(1, a.Count); // was notified forever
         Assert::AreEqual(2, b.Count);
         Assert::IsFalse(subject.Detach(a));
      }

      TEST_METHOD(DetachDuringNotify)
      {
         TestSubject subject;
         TestObserver a;
         a.bDetach = true;
         subject.Attach(a);
         subject.Notify();
         subject.Notify();
         Assert::AreEqual(1, a.Count);
      }

      TEST_METHOD(Copy_KeepsObserversApart)
      {
         // a dialog edits a copy of a library entry and assigns it back
         TestSubject subject;
         TestObserver a, b;
         subject.Attach(a);

         TestSubject copy(subject);
         copy.Attach(b);
         copy.Value = 3;
         copy.Notify();
         Assert::AreEqual(0, a.Count);
         Assert::AreEqual(1, b.Count);

         subject = copy;
         Assert::AreEqual(3, subject.Value);
         subject.Notify();
         Assert::AreEqual(1, a.Count);
         Assert::AreEqual(1, b.Count);
      }
   };
}
