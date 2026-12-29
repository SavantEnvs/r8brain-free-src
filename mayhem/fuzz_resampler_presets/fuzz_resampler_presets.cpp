// Fuzzes the preset resamplers CDSPResampler16 / 16IR / 24 with common audio rates (so the
// power-of-2 half-band up/down-sampler chains are reached), driving a stream of process()
// blocks of varying length with clear() in between. Samples are bytes scaled to [-1,1).
#include <stdint.h>
#include <vector>
#include "CDSPResampler.h"

using namespace r8b;

static double sink;

static const double Rates[] = { 8000, 11025, 16000, 22050, 32000, 44100,
	48000, 88200, 96000, 176400, 192000, 352800, 384000 };

extern "C" int LLVMFuzzerTestOneInput( const uint8_t* data, size_t size )
{
	// Contract: 5 header bytes (variant, rates, MaxInLen, transition band).
	if( size < 5 )
	{
		return( -1 );
	}

	const int nr = (int) ( sizeof( Rates ) / sizeof( Rates[ 0 ]));
	const double src = Rates[ data[ 1 ] % nr ];
	const double dst = Rates[ data[ 2 ] % nr ];
	const int maxin = 1 + data[ 3 ] * 16;
	// Documented TransBand range 0.5..45.
	const double tb = 0.5 + 44.5 * data[ 4 ] / 255.0;
	const int var = data[ 0 ] % 3;
	data += 5;
	size -= 5;

	CDSPResampler* rs;
	if( var == 0 )
	{
		rs = new CDSPResampler16( src, dst, maxin, tb );
	}
	else
	if( var == 1 )
	{
		rs = new CDSPResampler16IR( src, dst, maxin, tb );
	}
	else
	{
		rs = new CDSPResampler24( src, dst, maxin, tb );
	}

	std :: vector< double > buf( maxin );
	size_t pos = 0;
	while( pos < size )
	{
		const uint8_t op = data[ pos++ ];
		if( op % 8 == 0 )
		{
			rs -> clear();
			continue;
		}

		int l = ( op >> 3 ) * 24 + 1;
		if( l > maxin )
		{
			l = maxin;
		}

		for( int i = 0; i < l; i++ )
		{
			const size_t k = pos + i;
			buf[ i ] = ( k < size ? ( data[ k ] - 128 ) / 128.0 : 0.0 );
		}

		pos += l;
		double* o;
		const int ol = rs -> process( &buf[ 0 ], l, o );
		for( int i = 0; i < ol; i++ )
		{
			sink += o[ i ];
		}
	}

	delete rs;
	return( 0 );
}
