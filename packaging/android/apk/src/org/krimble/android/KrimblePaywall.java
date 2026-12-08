// SPDX-License-Identifier: GPL-3.0-or-later
package org.krimble.android;

import android.app.Activity;
import android.app.AlertDialog;
import android.util.Log;

import com.android.billingclient.api.ProductDetails;

import org.krimble.R;

import java.util.List;

// Krimble 2026-12-08 12:07 PM MST: he said "Does it need to be more than just using the app?" and "$3.99 per month. No discounts."
// The subscription unlocks the app. Once the app has loaded and Play reports the Krimble subscription for sale but not owned,
// this dialog stays up until the user subscribes or closes Krimble. When Play billing can't answer (no Play services, no
// network, or the product isn't set up in Play Console yet), nothing is blocked.
public final class KrimblePaywall {
    private static final String TAG = "krimble.Paywall";
    static final String PRODUCT_ID = "krimblemonthly";

    private static AlertDialog sDialog = null;

    private KrimblePaywall() {
    }

    // Called on the UI thread whenever the billing state or the loaded state changes.
    static void update(Activity activity, boolean applicationLoaded) {
        DonationHelper helper = DonationHelper.getInstance();
        int state = helper.getStateForPaywall();
        boolean owned = DonationHelper.isProductOwned(PRODUCT_ID);
        ProductDetails details = findDetails(helper.getProductDetails());
        boolean block = applicationLoaded && !owned && state == DonationHelper.STATE_NOSUPPORT_PUBLIC && details != null;
        Log.d(TAG, "update loaded=" + applicationLoaded + " state=" + state + " owned=" + owned + " details=" + (details != null) + " block=" + block);
        if (block) {
            show(activity, details);
        } else if (sDialog != null && (owned || state == DonationHelper.STATE_SUPPORTER_PUBLIC)) {
            sDialog.dismiss();
            sDialog = null;
        }
    }

    private static ProductDetails findDetails(List<ProductDetails> list) {
        for (ProductDetails pd : list) {
            if (PRODUCT_ID.equals(pd.getProductId())) return pd;
        }
        return null;
    }

    private static void show(Activity activity, ProductDetails details) {
        if (sDialog != null && sDialog.isShowing()) return;
        DonationOffer offer = DonationOffer.fromProductDetails(activity, details);
        String price = null;
        try {
            List<ProductDetails.SubscriptionOfferDetails> offers = details.getSubscriptionOfferDetails();
            if (offers != null && !offers.isEmpty()) {
                List<ProductDetails.PricingPhase> phases = offers.get(0).getPricingPhases().getPricingPhaseList();
                if (!phases.isEmpty()) price = phases.get(phases.size() - 1).getFormattedPrice().trim();
            }
        } catch (Exception e) {
            Log.w(TAG, "No price in product details", e);
        }
        String message = (price == null || price.isEmpty())
                ? activity.getString(R.string.krimble_paywall_message_no_price)
                : activity.getString(R.string.krimble_paywall_message, price);
        String subscribe = offer != null && offer.getButtonText() != null ? offer.getButtonText() : activity.getString(R.string.krimble_paywall_subscribe);
        sDialog = new AlertDialog.Builder(activity)
                .setTitle(R.string.krimble_paywall_title)
                .setMessage(message)
                .setCancelable(false)
                .setPositiveButton(subscribe, null)
                .setNegativeButton(R.string.krimble_paywall_close, null)
                .create();
        sDialog.setCanceledOnTouchOutside(false);
        sDialog.setOnShowListener(d -> {
            // the buttons don't close the dialog: it closes only when the subscription is owned
            sDialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(v -> {
                if (offer != null) {
                    DonationHelper.getInstance().startBillingFlowWith(offer.getProductDetails(), offer.getOfferToken());
                } else {
                    DonationHelper.getInstance().startBillingFlowWith(details, null);
                }
            });
            sDialog.getButton(AlertDialog.BUTTON_NEGATIVE).setOnClickListener(v -> activity.finishAndRemoveTask());
        });
        sDialog.show();
    }
}
