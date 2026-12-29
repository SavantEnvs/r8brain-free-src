// Fuzzes the exported C API (DLL/r8bsrc.cpp): r8b_create / r8b_inlen / r8b_process /
// r8b_clear / r8b_delete. Input: 8 header bytes (rates, MaxInLen, TransBand, preset, requested
// output length) then raw samples, one byte each scaled to [-1,1).
#include <stdint.h>
#include <string.h>
#include <vector>
#include "DLL/r8bsrc.h"

static double sink;

extern "C" int LLVMFuzzerTestOneInput( const uint8_t* data, size_t size )
{
	// Contract: 9 header bytes.
	if( size < 9 )
	{
		return( -1 );
	}

	uint16_t v[ 4 ];
	memcpy( v, data, sizeof( v ));
	const double src = 8000.0 + v[ 0 ] * 3.0;
	const double dst = 8000.0 + v[ 1 ] * 3.0;
	const int maxin = 1 + v[ 2 ] % 4096;
	// r8b_create's ReqTransBand documented range 0.5..45.
	const double tb = 0.5 + 44.5 * data[ 6 ] / 255.0;
	const ER8BResamplerRes res = (ER8BResamplerRes) ( data[ 7 ] % 3 );
	const int reqout = v[ 3 ] % 8192 + ( data[ 8 ] & 1 );
	data += 9;
	size -= 9;

	CR8BResampler rs = r8b_create( src, dst, maxin, tb, res );
	const int need = r8b_inlen( rs, reqout );
	sink += need;

	std :: vector< double > buf( maxin );
	size_t pos = 0;
	int rounds = 0;
	while( pos < size )
	{
		int l = (int) ( size - pos );
		if( l > maxin )
		{
			l = maxin;
		}

		for( int i = 0; i < l; i++ )
		{
			buf[ i ] = ( data[ pos + i ] - 128 ) / 128.0;
		}

		pos += l;
		double* o;
		const int ol = r8b_process( rs, &buf[ 0 ], l, o );
		for( int i = 0; i < ol; i++ )
		{
			sink += o[ i ];
		}

		if( ++rounds % 3 == 0 )
		{
			r8b_clear( rs );
		}
	}

	r8b_delete( rs );
	return( 0 );
}
