#pragma once

#include <GeomModel/Rectangle.h>
#include <LRFD/RebarPool.h>
#include <Stability/StabilityProblem.h>

namespace StabilityUnitTests
{
   // Provides a rectangular girder with one row of #5 bars at the top, for the higher tension stress limit
   class BondedReinforcement : public WBFL::Stability::IAlternateTensStressDataProvider
   {
   public:
      BondedReinforcement(Float64 width, Float64 height, IndexType nBars) : m_Width(width), m_Height(height), m_nBars(nBars) {}

      static const WBFL::Materials::Rebar& GetBar()
      {
         using WBFL::Materials::Rebar;
         return *WBFL::LRFD::RebarPool::GetInstance()->GetRebar(Rebar::Type::A615, Rebar::Grade60, Rebar::Size::bs5);
      }

      std::shared_ptr<const WBFL::Geometry::Shape> GetGirderShape(Float64 /*Xs*/) const override
      {
         return std::make_shared<WBFL::Geometry::Rectangle>(WBFL::Geometry::Point2d(0, 0), m_Width, m_Height);
      }

      WBFL::GenericBridge::RebarSection GetRebarSection(Float64 /*Xs*/) const override
      {
         using WBFL::GenericBridge::HookType;
         WBFL::GenericBridge::RebarSection section;
         const auto rebar = std::make_shared<WBFL::GenericBridge::Rebar>(GetBar(), 0);
         for (IndexType i = 0; i < m_nBars; i++)
         {
            section.push_back({ { m_Width * ((i + 0.5) / m_nBars - 0.5), -0.05 }, 10.0, 10.0, HookType::None, HookType::None, rebar });
         }
         return section;
      }

   private:
      Float64 m_Width, m_Height;
      IndexType m_nBars;
   };
}
