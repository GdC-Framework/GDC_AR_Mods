//! Random points inside a polyline of the world.
//! The polyline is cut into triangles once: a point is drawn in a triangle picked in proportion
//! to its area, so every draw falls in the zone and the points are spread evenly over it.
//! Points in water or on ground steeper than the given slope are skipped.
//! Used by GDC_RandomPatrolWaypoint.
class GDC_PatrolZone
{
	protected static const int MAX_TRIES = 50;				//!< random points tried for one search
	protected static const float WATER_CHECK_HEIGHT = 0.1;	//!< m above the ground: deeper water rejects the point
	protected static const float ALIGNED_EPSILON = 0.01;	//!< m^2, twice the triangle area below which three points count as aligned
	protected static const float MIN_AREA = 1;				//!< m^2, smallest polyline area accepted

	protected ref array<vector> m_aPolygon = {};			//!< polyline points in world space
	protected ref array<vector> m_aTriangles = {};			//!< the polyline cut into triangles, 3 corners each; empty when it crosses itself
	protected ref array<float> m_aCumulativeAreas = {};		//!< area of the triangles up to each one (m^2)
	protected float m_fMinX;
	protected float m_fMaxX;
	protected float m_fMinZ;
	protected float m_fMaxZ;

	//------------------------------------------------------------------------------------------------
	//! Uses a polyline of the world as the zone; its last point joins the first.
	//! \return false when the world has no polyline of at least 3 points with this name, or when it encloses no area (the zone is left unchanged)
	bool SetPolyline(notnull BaseWorld world, string name)
	{
		if (name.IsEmpty())
			return false;

		ShapeEntity shape = ShapeEntity.Cast(world.FindEntityByName(name));
		if (!shape || shape.GetPointCount() < 3)
			return false;

		array<vector> points = {};
		shape.GetPointsPositions(points);

		vector transform[4];
		shape.GetWorldTransform(transform);

		array<vector> polygon = {};
		foreach (vector point : points)
		{
			polygon.Insert(point.Multiply4(transform));
		}

		array<vector> triangles = {};
		array<float> cumulativeAreas = {};
		bool cut = Triangulate(polygon, triangles, cumulativeAreas);

		// Flat polyline (points aligned or on top of each other): no area to draw points in.
		if (cut && (cumulativeAreas.IsEmpty() || cumulativeAreas[cumulativeAreas.Count() - 1] < MIN_AREA))
			return false;

		if (!cut)
		{
			Print(string.Format("[GDC_PatrolZone] The polyline '%1' crosses itself; redraw it without crossings (meanwhile its points are drawn in its bounding box)", name), LogLevel.WARNING);
			triangles.Clear();
			cumulativeAreas.Clear();
		}

		m_aPolygon = polygon;
		m_aTriangles = triangles;
		m_aCumulativeAreas = cumulativeAreas;

		// Bounding box, used only when the polyline crosses itself
		m_fMinX = m_aPolygon[0][0];
		m_fMaxX = m_fMinX;
		m_fMinZ = m_aPolygon[0][2];
		m_fMaxZ = m_fMinZ;
		foreach (vector corner : m_aPolygon)
		{
			m_fMinX = Math.Min(m_fMinX, corner[0]);
			m_fMaxX = Math.Max(m_fMaxX, corner[0]);
			m_fMinZ = Math.Min(m_fMinZ, corner[2]);
			m_fMaxZ = Math.Max(m_fMaxZ, corner[2]);
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Picks a usable point of the zone, at least minDistance from `from` when possible.
	//! \param[in] from point the group comes from
	//! \param[in] minDistance shortest distance from `from` (m); when no usable point is that far, the farthest one found is used
	//! \param[in] maxSlope steepest ground accepted (degrees)
	//! \param[out] point found point, on the ground
	//! \return false when none of the tried points was usable
	bool FindPoint(notnull BaseWorld world, vector from, float minDistance, float maxSlope, out vector point)
	{
		bool found;
		float farthestSq = -1;
		float minDistanceSq = minDistance * minDistance;

		for (int i = 0; i < MAX_TRIES; i++)
		{
			vector candidate;
			if (!GetRandomPoint(candidate))
				continue;

			candidate[1] = world.GetSurfaceY(candidate[0], candidate[2]);
			if (!IsUsable(world, candidate, maxSlope))
				continue;

			float distanceSq = vector.DistanceSqXZ(candidate, from);
			if (distanceSq >= minDistanceSq)
			{
				point = candidate;
				return true;
			}

			// Kept in case the zone is too small for minDistance
			if (distanceSq > farthestSq)
			{
				farthestSq = distanceSq;
				point = candidate;
				found = true;
			}
		}

		return found;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] point random point of the zone (height not set)
	//! \return false when the point fell outside the zone (only with a polyline that crosses itself), or when no polyline is set
	protected bool GetRandomPoint(out vector point)
	{
		if (!m_aTriangles.IsEmpty())
		{
			point = GetRandomPointInTriangles();
			return true;
		}

		if (m_aPolygon.IsEmpty())
			return false;

		// Polyline that crosses itself: a point of its bounding box, kept only when inside it
		point = Vector(Math.RandomFloat(m_fMinX, m_fMaxX), 0, Math.RandomFloat(m_fMinZ, m_fMaxZ));
		return Math2D.IsPointInPolygonXZ(m_aPolygon, point);
	}

	//------------------------------------------------------------------------------------------------
	//! \return random point of the triangles, evenly spread over their whole area (height not set)
	protected vector GetRandomPointInTriangles()
	{
		// A triangle picked in proportion to its area...
		int last = m_aCumulativeAreas.Count() - 1;
		float pick = Math.RandomFloat(0, m_aCumulativeAreas[last]);
		int triangle = last;
		for (int i = 0; i < last; i++)
		{
			if (pick <= m_aCumulativeAreas[i])
			{
				triangle = i;
				break;
			}
		}

		// ...then a point of the parallelogram built on two of its sides, folded back into the
		// triangle when it falls in the other half.
		float u = Math.RandomFloat01();
		float v = Math.RandomFloat01();
		if (u + v > 1)
		{
			u = 1 - u;
			v = 1 - v;
		}

		vector a = m_aTriangles[triangle * 3];
		vector b = m_aTriangles[triangle * 3 + 1];
		vector c = m_aTriangles[triangle * 3 + 2];
		return a + (b - a) * u + (c - a) * v;
	}

	//------------------------------------------------------------------------------------------------
	//! Cuts a polygon into triangles in the X-Z plane, by removing its "ears" one by one (ear clipping):
	//! a convex corner whose triangle holds no other corner is cut off, until 3 corners are left.
	//! \param[in] polygon corners, the last one joining the first
	//! \param[out] triangles 3 corners per triangle
	//! \param[out] cumulativeAreas area of the triangles up to each one (m^2)
	//! \return false when the polygon crosses itself (no ear left to cut)
	protected static bool Triangulate(array<vector> polygon, notnull array<vector> triangles, notnull array<float> cumulativeAreas)
	{
		// Corners still to cut, without repeated points
		array<int> remaining = {};
		int count = polygon.Count();
		for (int i = 0; i < count; i++)
		{
			if (vector.DistanceSqXZ(polygon[i], polygon[(i + 1) % count]) > ALIGNED_EPSILON)
				remaining.Insert(i);
		}

		if (remaining.Count() < 3)
			return true;

		// Turning direction of the polygon, to tell convex corners from concave ones
		float orientation = 1;
		if (GetDoubleArea(polygon, remaining) < 0)
			orientation = -1;

		float totalArea = 0;
		while (remaining.Count() >= 3)
		{
			int n = remaining.Count();
			bool clipped = false;

			for (int corner = 0; corner < n; corner++)
			{
				vector a = polygon[remaining[(corner + n - 1) % n]];
				vector b = polygon[remaining[corner]];
				vector c = polygon[remaining[(corner + 1) % n]];
				float turn = Cross(a, b, c) * orientation;

				if (turn > ALIGNED_EPSILON)
				{
					// Convex corner: an ear when no other corner lies in its triangle
					if (HasCornerInside(polygon, remaining, corner, a, b, c, orientation))
						continue;

					triangles.Insert(a);
					triangles.Insert(b);
					triangles.Insert(c);
					totalArea += turn * 0.5;
					cumulativeAreas.Insert(totalArea);
				}
				else if (turn < -ALIGNED_EPSILON)
				{
					continue;	// concave corner
				}
				// else: aligned with its neighbours, removed without a triangle

				remaining.RemoveOrdered(corner);
				clipped = true;
				break;
			}

			if (!clipped)
				return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return twice the signed area of the polygon made of these corners: its sign gives the turning direction
	protected static float GetDoubleArea(array<vector> polygon, array<int> corners)
	{
		// Fan of triangles from the first corner, with differences of coordinates to keep float precision
		float doubleArea = 0;
		vector origin = polygon[corners[0]];
		for (int i = 1, last = corners.Count() - 1; i < last; i++)
		{
			doubleArea += Cross(origin, polygon[corners[i]], polygon[corners[i + 1]]);
		}

		return doubleArea;
	}

	//------------------------------------------------------------------------------------------------
	//! \return twice the signed area of the triangle a b c in the X-Z plane (positive when it turns one way, negative the other)
	protected static float Cross(vector a, vector b, vector c)
	{
		return (b[0] - a[0]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[0] - a[0]);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] corner index in remaining of corner b, between a and c
	//! \return true when a remaining corner other than a, b and c lies in the triangle a b c or on its sides
	protected static bool HasCornerInside(array<vector> polygon, array<int> remaining, int corner, vector a, vector b, vector c, float orientation)
	{
		int n = remaining.Count();
		int previous = (corner + n - 1) % n;
		int next = (corner + 1) % n;

		for (int i = 0; i < n; i++)
		{
			if (i == previous || i == corner || i == next)
				continue;

			vector point = polygon[remaining[i]];
			if (Cross(a, b, point) * orientation >= -ALIGNED_EPSILON && Cross(b, c, point) * orientation >= -ALIGNED_EPSILON && Cross(c, a, point) * orientation >= -ALIGNED_EPSILON)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] point point on the ground
	//! \return false when the point is in water (sea, pond, river) or on ground steeper than maxSlope
	protected static bool IsUsable(BaseWorld world, vector point, float maxSlope)
	{
		if (ChimeraWorldUtils.TryGetWaterSurfaceSimple(world, point + Vector(0, WATER_CHECK_HEIGHT, 0)))
			return false;

		vector ground = point;
		vector normal = SCR_TerrainHelper.GetTerrainNormal(ground, world);
		float slope = Math.Acos(Math.Clamp(normal[1], -1, 1)) * Math.RAD2DEG;
		return slope <= maxSlope;
	}
}
