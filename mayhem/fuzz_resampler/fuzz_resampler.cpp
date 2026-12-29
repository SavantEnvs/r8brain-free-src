// Fuzzes r8b::CDSPResampler (the full configurable constructor, process() and oneshot()).
// Input layout: 9 header bytes pick the rates, MaxInLen, transition band, attenuation and
// phase response; every following 8 bytes are one raw double sample (NaN/Inf included).
#include <stdint.h>
#include <string.h>
#include <vector>
#include "CDSPResampler.h"

using namespace r8b;

static double sink;

extern "C" int LLVMFuzzerTestOneInput( const uint8_t* data, size_t size )
{
	// Contract: the header needs 9 bytes; anything shorter has no parameters to decode.
	if( size < 9 )
	{
		return( -1 );
	}

	uint16_t v[ 3 ];
	memcpy( v, data, sizeof( v ));
	// Documented ranges (CDSPResampler docs): rates > 0, MaxInLen > 0,
	// TransBand 0.5..45, Atten 49..218. Rates 8k..204k keep the ratio <= 25.
	const double src = 8000.0 + v[ 0 ] * 3.0;
	const double dst = 8000.0 + v[ 1 ] * 3.0;
	const int maxin = 1 + v[ 2 ] % 4096;
	const double tb = CDSPFIRFilter :: getLPMinTransBand() +
		( CDSPFIRFilter :: getLPMaxTransBand() -
		CDSPFIRFilter :: getLPMinTransBand() ) * data[ 6 ] / 255.0;
	const double at = CDSPFIRFilter :: getLPMinAtten() +
		( CDSPFIRFilter :: getLPMaxAtten() - CDSPFIRFilter :: getLPMinAtten() ) *
		data[ 7 ] / 255.0;
	const EDSPFilterPhaseResponse ph = ( data[ 8 ] & 1 ) ? fprMinPhase :
		fprLinearPhase;
	data += 9;
	size -= 9;

	const size_t ns = size / 8;
	std :: vector< double > in( ns );
	if( ns > 0 )
	{
		memcpy( &in[ 0 ], data, ns * 8 );
	}

	{
		CDSPResampler rs( src, dst, maxin, tb, at, ph );
		size_t pos = 0;
		while( pos < ns )
		{
			const int l = (int) ( ns - pos < (size_t) maxin ? ns - pos : maxin );
			double* op;
			const int ol = rs.process( &in[ pos ], l, op );
			for( int i = 0; i < ol; i++ )
			{
				sink += op[ i ];
			}
			pos += l;
		}
	}

	if( ns > 0 )
	{
		const int il = (int) ( ns < 1024 ? ns : 1024 );
		const int ol = 1 + (int) ( il * dst / src );
		std :: vector< double > out( ol );
		CDSPResampler rs( src, dst, maxin, tb, at, ph );
		rs.oneshot( &in[ 0 ], il, &out[ 0 ], ol );
		sink += out[ ol - 1 ];
	}

	return( 0 );
}
