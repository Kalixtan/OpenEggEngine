// MIT License

// Copyright (c) 2019 Erin Catto

// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:

// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.

// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#include "box2d/b2_collision.h"
#include "box2d/b2_distance.h"
#include "box2d/b2_circle_shape.h"
#include "box2d/b2_polygon_shape.h"
#include "box2d/b2_time_of_impact.h"
#include "box2d/b2_timer.h"

#include <stdio.h>

B2_API float b2_toiTime, b2_toiMaxTime;
B2_API int32 b2_toiCalls, b2_toiIters, b2_toiMaxIters;
B2_API int32 b2_toiRootIters, b2_toiMaxRootIters;

//
struct b2SeparationFunction
{
	enum Type
	{
		e_points,
		e_faceA,
		e_faceB
	};

	// TODO_ERIN might not need to return the separation

	float Initialize(const b2SimplexCache* cache,
		const b2DistanceProxy* proxyA, const b2Sweep& sweepA,
		const b2DistanceProxy* proxyB, const b2Sweep& sweepB,
		float t1)
	{
		m_proxyA = proxyA;
		m_proxyB = proxyB;
		int32 count = cache->count;
		b2Assert(0 < count && count < 3);

		m_sweepA = sweepA;
		m_sweepB = sweepB;

		b2Transform xfA, xfB;
		m_sweepA.GetTransform(&xfA, t1);
		m_sweepB.GetTransform(&xfB, t1);

		if (count == 1)
		{
			m_type = e_points;
			b2Vec2 localPointA = m_proxyA->GetVertex(cache->indexA[0]);
			b2Vec2 localPointB = m_proxyB->GetVertex(cache->indexB[0]);
			b2Vec2 pointA = b2Mul(xfA, localPointA);
			b2Vec2 pointB = b2Mul(xfB, localPointB);
			m_axis = pointB - pointA;
			float s = m_axis.Normalize();
			return s;
		}
		else if (cache->indexA[0] == cache->indexA[1] && cache->indexB[0] != cache->indexB[1])
		{
			// Two points on B and one on A.
			m_type = e_faceB;
			b2Vec2 localPointB1 = proxyB->GetVertex(cache->indexB[0]);
			b2Vec2 localPointB2 = proxyB->GetVertex(cache->indexB[1]);

			m_axis = b2Cross(localPointB2 - localPointB1, 1.0f);
			m_axis.Normalize();
			b2Vec2 normal = b2Mul(xfB.q, m_axis);

			m_localPoint = 0.5f * (localPointB1 + localPointB2);
			b2Vec2 pointB = b2Mul(xfB, m_localPoint);

			b2Vec2 localPointA = proxyA->GetVertex(cache->indexA[0]);
			b2Vec2 pointA = b2Mul(xfA, localPointA);

			float s = b2Dot(pointA - pointB, normal);
			if (s < 0.0f)
			{
				m_axis = -m_axis;
				s = -s;
			}
			return s;
		}
		else if (cache->indexB[0] != cache->indexB[1])
		{
			// Select the separating axis for two edges.
			b2Vec2 a0 = proxyA->GetVertex(cache->indexA[0]);
			b2Vec2 a1 = proxyA->GetVertex(cache->indexA[1]);
			b2Vec2 b0 = proxyB->GetVertex(cache->indexB[0]);
			b2Vec2 b1 = proxyB->GetVertex(cache->indexB[1]);
			b2Vec2 wa0 = b2Mul(xfA, a0), wb0 = b2Mul(xfB, b0);
			b2Vec2 u = b2Mul(xfA.q, a1-a0), v = b2Mul(xfB.q, b1-b0), w = wa0-wb0;
			float aa=b2Dot(u,u), bb=b2Dot(u,v), cc=b2Dot(v,v);
			float dd=b2Dot(u,w), ee=b2Dot(v,w), det=fmaf(aa,cc,-(bb*bb));
			float sa = det != 0.0f ? b2Clamp(fmaf(bb,ee,-(dd*cc))/det,0.0f,1.0f) : 0.0f;
			float sb = (bb*sa+ee)/cc;
			if (sb < 0.0f) { sb=0.0f; sa=b2Clamp(-dd/aa,0.0f,1.0f); }
			else if (sb > 1.0f) { sb=1.0f; sa=b2Clamp((bb-dd)/aa,0.0f,1.0f); }
			b2Vec2 localA=a0+sa*(a1-a0), localB=b0+sb*(b1-b0);
			b2Vec2 pointA=b2Mul(xfA,localA), pointB=b2Mul(xfB,localB);
			if (sa==0.0f || sa==1.0f) {
				m_type=e_faceB; m_axis=b2Cross(b1-b0,1.0f); m_axis.Normalize(); m_localPoint=localB;
				float separation=b2Dot(pointA-pointB,b2Mul(xfB.q,m_axis));
				if (separation<0.0f) { m_axis=-m_axis; separation=-separation; }
				return separation;
			}
			m_type=e_faceA; m_axis=b2Cross(a1-a0,1.0f); m_axis.Normalize(); m_localPoint=localA;
			float separation=b2Dot(pointB-pointA,b2Mul(xfA.q,m_axis));
			if (separation<0.0f) { m_axis=-m_axis; separation=-separation; }
			return separation;
		}
		else
		{
			// Two points on A and one or two points on B.
			m_type = e_faceA;
			b2Vec2 localPointA1 = m_proxyA->GetVertex(cache->indexA[0]);
			b2Vec2 localPointA2 = m_proxyA->GetVertex(cache->indexA[1]);
			
			m_axis = b2Cross(localPointA2 - localPointA1, 1.0f);
			m_axis.Normalize();
			b2Vec2 normal = b2Mul(xfA.q, m_axis);

			m_localPoint = 0.5f * (localPointA1 + localPointA2);
			b2Vec2 pointA = b2Mul(xfA, m_localPoint);

			b2Vec2 localPointB = m_proxyB->GetVertex(cache->indexB[0]);
			b2Vec2 pointB = b2Mul(xfB, localPointB);

			float s = b2Dot(pointB - pointA, normal);
			if (s < 0.0f)
			{
				m_axis = -m_axis;
				s = -s;
			}
			return s;
		}
	}

	//
	float FindMinSeparation(int32* indexA, int32* indexB, float t) const
	{
		b2Transform xfA, xfB;
		m_sweepA.GetTransform(&xfA, t);
		m_sweepB.GetTransform(&xfB, t);

		switch (m_type)
		{
		case e_points:
			{
				b2Vec2 axisA = b2MulT(xfA.q,  m_axis);
				b2Vec2 axisB = b2MulT(xfB.q, -m_axis);

				*indexA = m_proxyA->GetSupport(axisA);
				*indexB = m_proxyB->GetSupport(axisB);

				b2Vec2 localPointA = m_proxyA->GetVertex(*indexA);
				b2Vec2 localPointB = m_proxyB->GetVertex(*indexB);
				
				b2Vec2 pointA = b2Mul(xfA, localPointA);
				b2Vec2 pointB = b2Mul(xfB, localPointB);

				float separation = b2Dot(pointB - pointA, m_axis);
				return separation;
			}

		case e_faceA:
			{
				b2Vec2 normal = b2Mul(xfA.q, m_axis);
				b2Vec2 pointA = b2Mul(xfA, m_localPoint);

				b2Vec2 axisB = b2MulT(xfB.q, -normal);
				
				*indexA = -1;
				*indexB = m_proxyB->GetSupport(axisB);

				b2Vec2 localPointB = m_proxyB->GetVertex(*indexB);
				b2Vec2 pointB = b2Mul(xfB, localPointB);

				float separation = b2Dot(pointB - pointA, normal);
				return separation;
			}

		case e_faceB:
			{
				b2Vec2 normal = b2Mul(xfB.q, m_axis);
				b2Vec2 pointB = b2Mul(xfB, m_localPoint);

				b2Vec2 axisA = b2MulT(xfA.q, -normal);

				*indexB = -1;
				*indexA = m_proxyA->GetSupport(axisA);

				b2Vec2 localPointA = m_proxyA->GetVertex(*indexA);
				b2Vec2 pointA = b2Mul(xfA, localPointA);

				float separation = b2Dot(pointA - pointB, normal);
				return separation;
			}

		default:
			b2Assert(false);
			*indexA = -1;
			*indexB = -1;
			return 0.0f;
		}
	}

	//
	float Evaluate(int32 indexA, int32 indexB, float t) const
	{
		b2Transform xfA, xfB;
		m_sweepA.GetTransform(&xfA, t);
		m_sweepB.GetTransform(&xfB, t);

		switch (m_type)
		{
		case e_points:
			{
				b2Vec2 localPointA = m_proxyA->GetVertex(indexA);
				b2Vec2 localPointB = m_proxyB->GetVertex(indexB);

				b2Vec2 pointA = b2Mul(xfA, localPointA);
				b2Vec2 pointB = b2Mul(xfB, localPointB);
				float separation = b2Dot(pointB - pointA, m_axis);

				return separation;
			}

		case e_faceA:
			{
				b2Vec2 normal = b2Mul(xfA.q, m_axis);
				b2Vec2 pointA = b2Mul(xfA, m_localPoint);

				b2Vec2 localPointB = m_proxyB->GetVertex(indexB);
				b2Vec2 pointB = b2Mul(xfB, localPointB);

				float separation = b2Dot(pointB - pointA, normal);
				return separation;
			}

		case e_faceB:
			{
				b2Vec2 normal = b2Mul(xfB.q, m_axis);
				b2Vec2 pointB = b2Mul(xfB, m_localPoint);

				b2Vec2 localPointA = m_proxyA->GetVertex(indexA);
				b2Vec2 pointA = b2Mul(xfA, localPointA);

				float separation = b2Dot(pointA - pointB, normal);
				return separation;
			}

		default:
			b2Assert(false);
			return 0.0f;
		}
	}

	float EvaluateRetail(float t) const
	{
		int32 a, b;
		return FindMinSeparation(&a, &b, t);
	}

	const b2DistanceProxy* m_proxyA;
	const b2DistanceProxy* m_proxyB;
	b2Sweep m_sweepA, m_sweepB;
	Type m_type;
	b2Vec2 m_localPoint;
	b2Vec2 m_axis;
};

// CCD via the local separating axis method. This seeks progression
// by computing the largest time at which separation is maintained.
void b2TimeOfImpact(b2TOIOutput* output, const b2TOIInput* input)
{
	b2Timer timer;

	++b2_toiCalls;

	output->state = b2TOIOutput::e_unknown;
	output->t = input->tMax;

	const b2DistanceProxy* proxyA = &input->proxyA;
	const b2DistanceProxy* proxyB = &input->proxyB;

	b2Sweep sweepA = input->sweepA;
	b2Sweep sweepB = input->sweepB;

	// Retail evaluates the original sweep angles without normalization.

	float tMax = input->tMax;

	// Recompute the separating axis after each accepted root.
	{
		const float radius = proxyA->m_radius + proxyB->m_radius;
		const float slop = 0.005f;
		float fraction = 0.0f, target = 0.0f;
		b2SimplexCache cache{};
		b2DistanceInput distanceInput;
		distanceInput.proxyA = *proxyA; distanceInput.proxyB = *proxyB;
		distanceInput.useRadii = false;
		for (int outer=0; outer<10; ++outer) {
			b2Transform xfA, xfB;
			sweepA.GetTransform(&xfA, fraction); sweepB.GetTransform(&xfB, fraction);
			distanceInput.transformA=xfA; distanceInput.transformB=xfB;
			b2DistanceOutput distance;
			b2Distance(&distance, &cache, &distanceInput);
			if (distance.distance <= 0.0f) { fraction=tMax; break; }
			b2SeparationFunction axis;
			axis.Initialize(&cache, proxyA, sweepA, proxyB, sweepB, fraction);
			int32 ia,ib;
			float start=axis.FindMinSeparation(&ia,&ib,fraction);
			if (start <= 0.0f) { fraction=tMax; break; }
			if (outer==0) {
				target=b2Max((start > radius ? .75f : .02f)*radius,b2Min(radius,start)-slop);
			}
			if (start-target < .5f*slop) { if (outer==0) fraction=tMax; break; }
			float end=axis.FindMinSeparation(&ia,&ib,tMax);
			if (end >= target) { fraction=tMax; break; }
			float lo=fraction, hi=tMax, candidate=fraction;
			bool converged=false;
			for (int root=0; root<10; ++root) {
				candidate = (root & 1) ? lo+(target-start)*(hi-lo)/(end-start) : .5f*(lo+hi);
				float sep=axis.FindMinSeparation(&ia,&ib,candidate);
				if (b2Abs(sep-target) < .025f*slop) { converged=true; break; }
				if (sep > target) { lo=candidate; start=sep; }
				else { hi=candidate; end=sep; }
			}
			if (!converged || candidate < fraction*1.0000119f) break;
			fraction=candidate;
		}
		output->t=fraction;
		output->state=fraction < tMax ? b2TOIOutput::e_touching : b2TOIOutput::e_separated;
		return;
	}

}
