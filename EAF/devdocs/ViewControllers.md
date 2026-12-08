View Controllers {#WBFL_EAF_ViewControllers}
================================================
A view controller lets code outside a view - an agent, a command handler, a script - control one
view that is already open: close it, minimise, maximise or restore it, and, for application-specific
controllers, change what it shows. `IEAFViewRegistrar` (see @ref WBFL_EAF_UIIntegration) registers a
view *type* and creates instances of it; a view controller controls one *instance*.

View controllers are plain C++ objects held by `std::shared_ptr`. They aren't COM objects: there is
no `IUnknown`, no interface ID and no reference counting of their own.

## The interface
`IEAFViewController` (`Include\EAF\EAFViewController.h`) is the interface every controller has:
~~~
class IEAFViewController
{
public:
   virtual ~IEAFViewController() = default;
   virtual bool IsOpen() const = 0;
   virtual void Close() = 0;
   virtual void Minimize() = 0;
   virtual void Maximize() = 0;
   virtual void Restore() = 0;
};
~~~
An application extends it with its own interface for what its view can do, for example
`IBridgeModelViewController : public IEAFViewController` in PGSuper adds the cut station, the view
mode and the span range.

## Getting a controller
The frame window of a controllable view derives from `CEAFViewControllerFactory`
(`Include\EAF\EAFViewControllerFactory.h`), and `GetViewController()` returns its controller. The
frame creates the controller the first time it's asked for and keeps it for the frame's lifetime.

`IEAFViewRegistrar::CreateView` returns the new view; its frame is the factory. Narrowing to an
application's interface is a `std::dynamic_pointer_cast`:
~~~
std::shared_ptr<IMyViewController> CMyAgent::CreateMyView()
{
   std::shared_ptr<IMyViewController> controller;
   GET_IFACE(IEAFViewRegistrar, pViewReg);
   CView* pView = pViewReg->CreateView(m_MyViewKey);
   if (pView)
   {
      auto* pFactory = dynamic_cast<CEAFViewControllerFactory*>(pView->GetParentFrame());
      if (pFactory)
         controller = std::dynamic_pointer_cast<IMyViewController>(pFactory->GetViewController());
   }
   return controller;
}
~~~
PGSuper's `IViews` (`CreateBridgeModelView`, `CreateGirderView`, `CreateLoadsView`, `CreateGraphView`)
works this way.

Graphs work the same way: `CEAFGraphChildFrame` is a `CEAFViewControllerFactory`, and it asks the
graph's builder for the controller through `CEAFGraphBuilderBase::CreateViewController()`, which a
graph builder overrides to supply its own.

## Writing a controller for your view
Derive the frame from `CEAFViewControllerFactory`, call `Init(this)` when the frame is created, and
override `CreateViewController()`. The usual pattern is a decorator: your controller holds the
standard controller made by the base class and passes the common functions on to it, and implements
the view-specific ones itself:
~~~
std::shared_ptr<IEAFViewController> CBridgeModelViewChildFrame::CreateViewController()
{
   auto stdController = CEAFViewControllerFactory::CreateViewController();

   auto pController = std::make_shared<CBridgeModelViewController>();
   pController->Init(this, stdController);

   return pController;
}

bool CBridgeModelViewController::IsOpen() const
{
   return m_pStdController->IsOpen();
}
~~~

## Lifetime: check IsOpen()
A caller may keep a controller after the user closes the view. The `shared_ptr` keeps the controller
alive, but not the frame. The factory owns a lifetime token (`GetFrameLifetime()`) that expires when
the frame is destroyed; the standard controller checks it, so `IsOpen()` returns `false` and the
standard functions do nothing once the view has closed.

An application controller that reaches its frame or view directly must check `IsOpen()` first:
~~~
void CMyViewController::ShowLabels(bool bShow)
{
   if (!IsOpen())
      return;
   m_pFrame->ShowLabels(bShow);
}
~~~
