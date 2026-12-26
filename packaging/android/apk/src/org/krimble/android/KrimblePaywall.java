// SPDX-License-Identifier: GPL-3.0-or-later
package org.krimble.android;

import android.app.Activity;
import android.app.AlertDialog;
import android.util.Log;
import android.content.Context;
import android.text.InputType;
import android.widget.EditText;
import android.widget.LinearLayout;

import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;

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

    // Only the SHA-256 verifier is shipped; the private 128-bit code is provided to Play reviewers separately.
    private static final String REVIEW_CODE_SHA256 = "0eb29f514215813b43be9e3a9ad36c74608a76b2d1c7c752cff7afb267deb119";
    private static final String REVIEW_PREFS = "krimble_review_access";
    private static final String REVIEW_UNLOCKED = "review_access_v1";
    private static AlertDialog sDialog = null;

    private KrimblePaywall() {
    }

    // Called on the UI thread whenever the billing state or the loaded state changes.
    static void update(Activity activity, boolean applicationLoaded) {
        DonationHelper helper = DonationHelper.getInstance();
        int state = helper.getStateForPaywall();
        boolean owned = DonationHelper.isProductOwned(PRODUCT_ID);
        ProductDetails details = findDetails(helper.getProductDetails());
        boolean reviewAccess = activity.getSharedPreferences(REVIEW_PREFS, Context.MODE_PRIVATE).getBoolean(REVIEW_UNLOCKED, false);
        boolean block = applicationLoaded && !reviewAccess && !owned && state == DonationHelper.STATE_NOSUPPORT_PUBLIC && details != null;
        Log.d(TAG, "update loaded=" + applicationLoaded + " state=" + state + " owned=" + owned + " details=" + (details != null) + " block=" + block);
        if (block) {
            show(activity, details);
        } else if (sDialog != null && (reviewAccess || owned || state == DonationHelper.STATE_SUPPORTER_PUBLIC)) {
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
                .setNeutralButton(R.string.krimble_review_entry, null)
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
            sDialog.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener(v -> showReviewEntry(activity));
        });
        sDialog.show();
    }

    private static boolean verifyReviewCode(String entered) {
        try {
            byte[] hash = MessageDigest.getInstance("SHA-256").digest(entered.trim().getBytes(StandardCharsets.UTF_8));
            byte[] expected = new byte[32];
            for (int i = 0; i < expected.length; i++) {
                expected[i] = (byte) Integer.parseInt(REVIEW_CODE_SHA256.substring(i * 2, i * 2 + 2), 16);
            }
            return MessageDigest.isEqual(hash, expected);
        } catch (NoSuchAlgorithmException e) {
            return false;
        }
    }

    private static void showReviewEntry(Activity activity) {
        EditText entry = new EditText(activity);
        entry.setSingleLine(true);
        entry.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD);
        entry.setHint(R.string.krimble_review_entry);
        LinearLayout content = new LinearLayout(activity);
        int padding = Math.round(20 * activity.getResources().getDisplayMetrics().density);
        content.setPadding(padding, 0, padding, 0);
        content.addView(entry, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT));
        AlertDialog review = new AlertDialog.Builder(activity)
                .setTitle(R.string.krimble_review_entry)
                .setView(content)
                .setNegativeButton(android.R.string.cancel, null)
                .setPositiveButton(R.string.krimble_review_unlock, null)
                .create();
        review.setOnShowListener(d -> review.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(v -> {
            if (!verifyReviewCode(entry.getText().toString())) {
                entry.setError(activity.getString(R.string.krimble_review_invalid));
                return;
            }
            boolean saved = activity.getSharedPreferences(REVIEW_PREFS, Context.MODE_PRIVATE)
                    .edit().putBoolean(REVIEW_UNLOCKED, true).commit();
            if (!saved) {
                entry.setError(activity.getString(R.string.krimble_review_save_failed));
                return;
            }
            review.dismiss();
            update(activity, true);
        }));
        review.show();
    }
}

