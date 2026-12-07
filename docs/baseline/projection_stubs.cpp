#include "StelTranslator.hpp"

// Minimal translator stubs so that the real StelProjector / StelSphereGeometry
// sources can be linked into the standalone baseline without pulling in the
// application's translation subsystem.  The projection test never calls q_().
StelTranslator* StelTranslator::globalTranslator = Q_NULLPTR;

QString StelTranslator::qtranslate(const QString& s, const QString&) const
{
	return s;
}
